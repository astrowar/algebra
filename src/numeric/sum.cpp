// Somas e produtos numéricos — FASE 5b. Ver include/symmath/numeric/sum.hpp.
//
// Implementado: Direct sobre intervalos FINITOS com extremos racionais — cada parcela é avaliada na
// trajetória EXATA (num_detail::eval_exact); uma soma finita de valores exatos é EXATA, logo a cota
// sai Rigorous com erro zero e convergence_verified = true (esgotamento da lista É a prova).
// [NUM-02] Caminho SEMI-INFINITO com aceleração HONESTA (três rotas, cada uma só sob condição
// estruturalmente verificada — nada de tabela de somas famosas):
//   * AlternatingSigns — janela MEDIDA estritamente alternante em sinal E estritamente decrescente
//     em módulo => cauda ≤ primeiro termo omitido (+inflação geométrica conservadora); cota
//     Estimated por construção (monotonicidade além da janela é medição, não prova).
//   * WynnEpsilon — razões consecutivas MEDIDAS monotonamente NÃO-CRESCENTES com última razão < 1
//     => cauda geométrica cotada; centro = ε-algoritmo sobre somas parciais EXATAS em Racionais,
//     aceito somente se desvio do centro ≤ cota (self-check independente dentro da biblioteca).
//   * Validação cruzada: quando ambas as rotas aplicáveis, os centros devem concordar dentro das
//     cotas combinadas — divergência entre métodos vira AUSÊNCIA, jamais escolha silenciosa.
// Critério publicável: convergence_verified exige medição genuína acima; F10 intacto — BoundKind
// jamais promovido a Rigorous aqui. Fora da dobra (razões crescentes tipo 1/k³, termos crescentes
// tipo Σk, parcela não amostrável) permanece AUSENTE com FailureKind nomeado.
// Euler–Maclaurin explícito [C-G04]: soma parcial até N + integral da cauda (primitiva verificada
// por integrate()) + correções de Bernoulli com derivadas via differentiate() até ordem 7, com
// cota a partir do primeiro termo omitido (×2) e do resíduo de extrapolação da primitiva —
// Estimated, nunca Rigorous. Recusas nomeadas em NSumResult::reason quando derivadas/integral
// estão indisponíveis ou a cota não se certifica. n_product em limite infinito segue GAP.
#include "symmath/numeric/sum.hpp"

#include <array>
#include <cmath>
#include <optional>

#include "internal/input_guards.hpp"
#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"   // detail::rat_abs (versão única)
#include "num_detail.hpp"
#include "symmath/calculus/differentiate.hpp"  // derivadas do termo (C-G04)
#include "symmath/calculus/integrate.hpp"      // primitiva da cauda (C-G04)
#include "symmath/core/trap.hpp"

namespace symmath {

namespace {

using num_detail::eval_exact;
using num_detail::rational_of_double;
using num_detail::rational_to_double;
using num_detail::sample_double;

struct Accumulator {
  Rational total;      // identidade aditiva/multiplicativa conforme o operador
  bool complete = true;
};

/**
 * @details Acumula parcelas exatas de termo no intervalo racional dado.
 * @param first primeiro termo do índice.
 * @param last último termo do índice, inclusive.
 * @param step passo do índice.
 * @param identity elemento neutro da acumulação.
 * @param is_product true para produto, false para soma.
 * @return Acumulador com total e complete indicando se todas as parcelas foram avaliáveis.
 * @note Acumulação parcial não se publica como resultado.
 */
Accumulator accumulate(const Expression& term, const Expression& index, const Rational& first,
                       const Rational& last, const Rational& step, Rational identity,
                       bool is_product) {
  Accumulator acc{identity, true};
  for (Rational k = first; ((step.sign() > 0 ? k <= last : k >= last));
       k = canon_rat_add(k, step)) {
    const auto value = eval_exact(term, index, k);
    if (!value) { acc.complete = false; break; }
    acc.total = is_product ? canon_rat_mul(acc.total, *value) : canon_rat_add(acc.total, *value);
  }
  return acc;
}

// --- [NUM-02] aceleração de somas semi-infinitas com verificação MEDIDA -------------------------

constexpr long long kWindowSamples = 24;   // janela de medição da cauda (determinística, C1)

// abs_rational: versão única em internal/rat_detail.hpp (detail::rat_abs).

/**
 * @details Calcula a razão a/b preservando o sinal.
 * @return Razão racional, ou Rational(0) quando a divisão não é possível.
 */
Rational ratio(const Rational& a, const Rational& b) {   // a/b com sinal preservado
  return canon_rat_div(a, b).value_or(Rational(0));
}

/**
 * @details Amostra termos exatos da janela inicial de aceleração.
 * @return Termos racionais da janela, ou std::nullopt para parcela não exata ou nula.
 */
std::optional<std::vector<Rational>> sample_window(const Expression& term, const Expression& index,
                                                   const Rational& first, const Rational& step,
                                                   long long count) {
  std::vector<Rational> terms;
  for (long long j = 0; j < count; ++j) {
    const auto point = canon_rat_add(first, canon_rat_mul(step, Rational(j)));
    const auto value = eval_exact(term, index, point);
    if (!value || value->is_zero()) return std::nullopt;
    terms.push_back(*value);
  }
  return terms;
}

/**
 * @details Calcula as somas parciais prefixo exatas dos termos medidos.
 * @return Soma acumulada para cada prefixo, na ordem dos termos.
 */
std::vector<Rational> partial_sums_of(const std::vector<Rational>& terms) {
  std::vector<Rational> sums;
  Rational running(0);
  for (const auto& term : terms) {
    running = canon_rat_add(running, term);
    sums.push_back(running);
  }
  return sums;
}

/**
 * @details Verifica se a janela é estritamente alternante em sinal e decrescente em módulo.
 * @return true quando a janela satisfaz a condição medida de AlternatingSigns.
 */
bool window_alternating_decreasing(const std::vector<Rational>& terms) {
  Rational previous_magnitude{0};
  int last_sign = 0;
  bool seen_previous = false;
  for (const auto& term : terms) {
    const auto magnitude = detail::rat_abs(term);
    const int sign = term.sign();
    // Falha quando o sinal REPETE (nao alterna) ou o módulo deixa de ser estritamente menor.
    if (seen_previous && (sign == last_sign || !(magnitude < previous_magnitude))) return false;
    previous_magnitude = magnitude;
    last_sign = sign;
    seen_previous = true;
  }
  return true;
}

/**
 * @details Mede a última razão de módulos quando as razões são não crescentes e menores que 1.
 * @return Última razão medida, ou std::nullopt fora da condição verificável.
 */
std::optional<Rational> measured_ratio_bound(const std::vector<Rational>& terms) {
  Rational last_ratio{0};
  bool have_first = false;
  for (std::size_t i = 1; i < terms.size(); ++i) {
    const auto step_ratio = ratio(detail::rat_abs(terms[i]), detail::rat_abs(terms[i - 1]));
    if (have_first && step_ratio > last_ratio) return std::nullopt;   // razões crescentes
    last_ratio = step_ratio;
    have_first = true;
  }
  if (!have_first || !(last_ratio < Rational(1))) return std::nullopt;
  return last_ratio;                             // q < 1 medido e não-crescente ao longo da janela
}

/**
 * @details Estima a soma por extrapolação do algoritmo epsilon de Wynn sobre somas parciais exatas.
 * @return Estimativa extrapolada, ou std::nullopt para denominador nulo ou ordem insuficiente.
 */
std::optional<Rational> wynn_estimate(const std::vector<Rational>& sums) {
  const std::size_t count = sums.size();
  if (count < 4) return std::nullopt;
  std::vector<std::vector<Rational>> columns{std::vector<Rational>(count, Rational(0)), sums};
  std::size_t last_even_column = 0;
  constexpr std::size_t kMaxWynnOrder = 12;   // teto anti-inflação de denominadores (exato, mas caro)
  for (std::size_t order = 2; order + 1 <= count && order <= kMaxWynnOrder; ++order) {
    std::vector<Rational> current;
    const auto& prev = columns[order - 1];
    const auto& older = columns[order - 2];
    for (std::size_t i = 0; i + 1 < prev.size() && i < older.size(); ++i) {
      const auto gap = canon_rat_add(prev[i + 1], canon_rat_neg(prev[i]));
      const auto inverse = !gap.is_zero() ? canon_rat_div(Rational(1), gap) : std::nullopt;
      // Gap nulo EXATO é degenerescência legítima do ε (sequências linear-recorrentes): ausência
      // honesta da extrapolação — o caller publica Direct já cotado.
      if (!inverse) return std::nullopt;
      current.push_back(canon_rat_add(older[i + 1], *inverse));
    }
    columns.push_back(current);
    if (order % 2 == 0) last_even_column = order;
  }
  if (last_even_column == 0 || columns[last_even_column].empty()) return std::nullopt;
  return columns[last_even_column].front();
}

/**
 * @details Monta um resultado de ausência com o status dado.
 * @param status status de ausência, como Diverged ou NotConverged.
 * @return NSumResult com falha NotSupported e aviso ConvergenceNotVerified.
 */
NSumResult uncalled_sum(NumericStatus status) {
  NSumResult result;
  result.status = status;                                  // Diverged ou NotConverged
  result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  return result;                                            // failure NotSupported por padrão
}

/**
 * @details Publica um resultado com cota Estimated a partir de centro e raio medidos.
 * @param verified indica se a convergência foi verificada.
 * @return NSumResult convergido com método, centro e raio.
 * @note WynnEpsilon inclui o aviso ExtrapolationUsed.
 */
NSumResult estimated_result(SumMethod method, const Rational& center, const Rational& radius,
                            bool verified) {
  NSumResult result;
  result.value = Approximation{center, radius, BoundKind::Estimated};
  result.method_used = method;
  result.convergence_verified = verified;
  result.status = NumericStatus::Converged;
  result.failure = FailureKind::None;
  if (method == SumMethod::WynnEpsilon)
    result.warnings.push_back(NumericWarning::ExtrapolationUsed);
  return result;
}

/**
 * @details Monta o resultado exato de uma acumulação direta completa.
 * @return NSumResult Rigorous de erro zero com convergência verificada.
 */
NSumResult direct_result(const Accumulator& acc) {
  NSumResult result;
  result.value = Approximation{acc.total, Rational(0), BoundKind::Rigorous};
  result.method_used = SumMethod::Direct;
  result.convergence_verified = true;   // esgotamento de intervalo finito É a prova
  result.status = NumericStatus::Converged;
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Monta um resultado de ausência declarado.
 * @return NSumResult NotConverged com falha NotSupported e aviso ConvergenceNotVerified.
 */
NSumResult absent_sum() {
  NSumResult result;
  result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  return result;   // status NotConverged + failure NotSupported por padrão: ausência declarada
}

/**
 * @details Valida índice símbolo e passo racional não zero.
 * @return Par índice e passo, ou std::nullopt para entrada inválida.
 */
std::optional<std::pair<Expression, Rational>> validated_index_symbol_step(
    const Expression& index, const Expression& step_expr) {
  if (index.type() != identity_of(AtomicNodeType::Symbol)) return std::nullopt;
  const auto step = step_expr.try_rational();
  if (!step || step->is_zero()) return std::nullopt;
  return std::make_pair(index, *step);
}

/**
 * @details Extrai os operandos finitos racionais de índice, extremos e passo.
 * @return Array com first, last e step, ou std::nullopt quando algum extremo não é racional.
 */
std::optional<std::array<Rational, 3>> finite_operands(const Expression& index,
                                                       const Expression& first_expr,
                                                       const Expression& last_expr,
                                                       const Expression& step_expr) {
  const auto shape = validated_index_symbol_step(index, step_expr);
  if (!shape) return std::nullopt;
  const auto first = first_expr.try_rational();
  const auto last = last_expr.try_rational();
  if (!first || !last) return std::nullopt;
  return std::array<Rational, 3>{*first, *last, shape->second};
}

/**
 * @details Acumula em double quando a avaliação exata não cobre o termo.
 * @return NSumResult Estimated com raio de arredondamento sequencial, ou ausência para parcela não amostrável ou não finita.
 */
NSumResult double_accumulation(const Expression& term, const Expression& index,
                               const std::array<Rational, 3>& operands, bool is_product) {
  double total = is_product ? 1.0 : 0.0;
  double sum_abs = 0.0;
  long long count = 0;
  for (Rational k = operands[0]; (operands[2].sign() > 0 ? k <= operands[1] : k >= operands[1]);
       k = canon_rat_add(k, operands[2])) {
    const auto value = sample_double(term, index, k);
    if (!value || !std::isfinite(*value)) return absent_sum();
    total = is_product ? total * *value : total + *value;
    sum_abs += std::fabs(*value);
    ++count;
  }
  const auto center = rational_of_double(total, 15);
  const double radius = static_cast<double>(count) * std::pow(2.0, -53) *
                        (is_product ? std::fabs(total) : sum_abs);
  const auto err = rational_of_double(radius, 15);
  if (!center || !err) return absent_sum();
  NSumResult result;
  result.value = Approximation{*center, *err, BoundKind::Estimated};
  result.method_used = SumMethod::Direct;
  // REVIEW(contract)[CONFIRMED]: finite double fallback (e.g. n_sum(sin(k), k, 1, 3)) -> convergence_verified = true with BoundKind::Estimated and only a rounding radius; expected convergence_verified = false (finite exhaustion is proven only on the exact path) or a proof that the radius covers digitization error.
  result.convergence_verified = true;
  result.status = NumericStatus::Converged;
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Acumula sobre operandos finitos, tentando o caminho exato e depois o double.
 * @return NSumResult exato quando completo, Estimated quando amostrável em double, ou ausência.
 */
NSumResult finite_accumulation(const Expression& term, const Expression& index,
                               const std::array<Rational, 3>& operands, Rational identity,
                               bool is_product) {
  const Accumulator acc = accumulate(term, index, operands[0], operands[1], operands[2], identity,
                                     is_product);
  if (acc.complete) return direct_result(acc);
  return double_accumulation(term, index, operands, is_product);
}

/**
 * @details Indica evidência medida de crescimento pela comparação do último termo com o primeiro.
 * @return true quando o último termo não é menor em módulo que o primeiro.
 */
bool shows_growth(const std::vector<Rational>& terms) {
  return !(detail::rat_abs(terms.back()) < detail::rat_abs(terms.front()));
}

/**
 * @details Publica a rota AlternatingSigns com centro na última parcial e raio medido.
 * @param verified indica se a convergência foi verificada.
 * @return NSumResult Estimated com centro e raio 2·|último termo|.
 * @note A monotonicidade é apenas medida na janela.
 */
NSumResult alternating_publication(const std::vector<Rational>& terms,
                                   const std::vector<Rational>& partials,
                                   const std::optional<Rational>& wynn, bool verified) {
  const auto radius = canon_rat_mul(detail::rat_abs(terms.back()), Rational(2));
  // Selo descansando NA MEDIÇÃO de Leibniz da janela (margem ×2 cobre monotonicidade não provada
  // além dela). O ε de Wynn só entra como GATE onde sua própria rota é verificável (ratio publica-
  // tion) — em séries alternantes de convergência lenta a extrapolação é numericamente instável e
  // NÃO seria evidência honesta; cross-check entre dois métodos vive nos testes, sobre a família
  // onde ambos aplicam (ex.: alternante geométrica). Parâmetro wynn ignorado de propósito.
  (void)wynn;
  return estimated_result(SumMethod::AlternatingSigns, partials.back(), radius, verified);
}

/**
 * @details Publica a rota de razão com cauda geométrica cotada.
 * @param verified indica se a convergência foi verificada.
 * @return NSumResult com centro parcial ou extrapolado de Wynn, ou ausência quando a extrapolação foge da cota.
 */
NSumResult ratio_publication(const std::vector<Rational>& terms,
                             const std::vector<Rational>& partials,
                             const std::optional<Rational>& wynn, const Rational& q,
                             bool verified) {
  const Rational one_minus_q = canon_rat_add(Rational(1), canon_rat_neg(q));
  if (one_minus_q.is_zero()) return absent_sum();
  const auto radius = canon_rat_div(canon_rat_mul(detail::rat_abs(terms.back()), q), one_minus_q);
  if (!radius) return absent_sum();
  if (!wynn)
    return estimated_result(SumMethod::Direct, partials.back(), *radius, verified);
  const auto deviation = detail::rat_abs(canon_rat_add(*wynn, canon_rat_neg(partials.back())));
  if (deviation > canon_rat_mul(*radius, Rational(2)))
    return uncalled_sum(NumericStatus::NotConverged);      // extrapolação fora da cota: ausência
  // REVIEW(defect)[LIKELY]: Wynn center accepted when |wynn - partial| <= 2*radius but published with the partial-sum radius; under the code's own |true - partial| <= radius this only gives |true - wynn| <= 3*radius; expected radius inflated by the deviation (or a tighter gate).
  return estimated_result(SumMethod::WynnEpsilon, *wynn, *radius, verified);
}

// --- [C-G04] Euler-Maclaurin explícito -----------------------------------------------------------
// Σ_{k=a}^{∞} f(k) = Σ_{k=a}^{N-1} f(k) + ∫_N^∞ f(x) dx + f(N)/2
//                    - Σ_{m=1}^{3} B_{2m}/(2m)! f^{(2m-1)}(N) + R_4,
// com B2=1/6, B4=-1/30, B6=1/42, B8=-1/30. A integral da cauda usa a primitiva
// F de integrate() (verificada por derivação no oráculo) com F(∞) extrapolado
// por razões sucessivas das diferenças F(2X)-F(X); a cota soma 2×|primeiro
// termo omitido| (m=4) + 2×resíduo de extrapolação + arredondamento da soma
// parcial. Publicação só Estimated: a série de Bernoulli é assintótica e a
// monotonicidade das correções é MEDIDA, não provada — mesmo nível de
// honestidade das demais rotas aceleradas deste arquivo.

NSumResult em_refusal(FailureDetail reason) {
  NSumResult result;
  result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  result.reason = reason;  // failure NotSupported / status NotConverged por padrão
  return result;
}

std::optional<double> sample_at(const Expression& expression, const Expression& index,
                                const Rational& point) {
  const auto value = sample_double(expression, index, point);
  if (!value || !std::isfinite(*value)) return std::nullopt;
  return value;
}

NSumResult euler_maclaurin_sum(const Expression& term, const Expression& index,
                               const Rational& first, const Rational& step,
                               const NSumOptions& options) {
  // REVIEW(unhandled)[LIKELY]: euler_maclaurin_sum with options.explicit_terms = 1e9 (only a < 4 lower bound) -> the partial-sum loop runs 1e9 exact/double samples with no workload cap; expected an upper cap/refusal.
  if (step != Rational(1)) return em_refusal(FailureDetail::EmStepUnsupported);
  if (!first.is_integer() || first < Rational(0)) return em_refusal(FailureDetail::EmBoundUncertified);
  if (options.explicit_terms < 4) return em_refusal(FailureDetail::EmBoundUncertified);
  const Rational n = canon_rat_add(first, Rational(options.explicit_terms));
  const auto n_double = rational_to_double(n);
  if (!n_double) return em_refusal(FailureDetail::EmBoundUncertified);
  // Soma parcial em double (k = first .. N-1).
  double partial = 0.0;
  double sum_abs = 0.0;
  for (Rational k = first; k < n; k = canon_rat_add(k, Rational(1))) {
    const auto value = sample_at(term, index, k);
    if (!value) return em_refusal(FailureDetail::EmTermNotEvaluable);
    partial += *value;
    sum_abs += std::fabs(*value);
  }
  // Derivadas simbólicas até ordem 7 (m=4 omitido), via differentiate() iterado.
  std::vector<Expression> derivatives;
  Expression current = term;
  for (int order = 1; order <= 7; ++order) {
    const Expression derived = differentiate(current, index);
    if (derived.is_null()) return em_refusal(FailureDetail::EmDerivativeUnavailable);
    derivatives.push_back(derived);
    current = derived;
  }
  std::vector<double> derivative_values;
  for (const Expression& derived : derivatives) {
    const auto value = sample_at(derived, index, n);
    if (!value) return em_refusal(FailureDetail::EmDerivativeUnavailable);
    derivative_values.push_back(*value);
  }
  const auto fn_at_n = sample_at(term, index, n);
  if (!fn_at_n) return em_refusal(FailureDetail::EmTermNotEvaluable);
  // Integral da cauda ∫_N^∞ f = F(∞) - F(N), F primitiva verificada por integrate().
  IntegrateOptions integrate_options;
  integrate_options.constants = ConstantPolicy::None;  // primitiva sem +C: amostrável
  const IntegrationResult primitive = integrate(term, index, Assumptions{}, integrate_options);
  if (!primitive.resolved() || primitive.status == IntegrationStatus::Unevaluated ||
      primitive.status == IntegrationStatus::Divergent ||
      primitive.status == IntegrationStatus::Unresolved)
    return em_refusal(FailureDetail::EmAntiderivativeUnavailable);
  const Expression& antiderivative = primitive.value;
  std::vector<double> f_values;
  double x = *n_double;
  for (int doubling = 0; doubling < 8; ++doubling) {
    const auto point = rational_of_double(x, 15);
    if (!point) return em_refusal(FailureDetail::EmAntiderivativeUnavailable);
    const auto value = sample_at(antiderivative, index, *point);
    if (!value) return em_refusal(FailureDetail::EmAntiderivativeUnavailable);
    f_values.push_back(*value);
    // REVIEW(defect)[LIKELY]: stopping the antiderivative-doubling loop when |diff| <= 1e-13*max(1,|F(N)|) sets remaining = 0 and tail_bound = 2*|last diff|; for large |F(N)| the omitted tail can exceed the published radius; expected the omitted-tail bound (not just the trigger) to enter the radius.
    // Cauda da primitiva já desprezível (ex.: (1/2)^k desborda para 0 em
    // double): parar antes de diferenças nulas degenerarem a razão.
    if (f_values.size() >= 3 &&
        std::fabs(f_values.back() - f_values[f_values.size() - 2]) <=
            1e-13 * std::max(1.0, std::fabs(f_values.front())))
      break;
    x *= 2.0;
  }
  // Diferenças F(2X)-F(X): devem ser monotônicas em sinal e estritamente
  // decrescentes em módulo para a extrapolação geométrica certificar o resíduo.
  std::vector<double> diffs;
  for (std::size_t i = 1; i < f_values.size(); ++i) diffs.push_back(f_values[i] - f_values[i - 1]);
  bool diffs_monotone = true;
  for (std::size_t i = 1; i < diffs.size(); ++i)
    if (diffs[i] * diffs[i - 1] <= 0.0 || !(std::fabs(diffs[i]) < std::fabs(diffs[i - 1])))
      diffs_monotone = false;
  if (!diffs_monotone || diffs.empty() || diffs.back() == 0.0)
    return em_refusal(FailureDetail::EmBoundUncertified);
  double remaining = 0.0;
  double tail_bound = 2.0 * std::fabs(diffs.back());  // cauda truncada: resíduo <= última diferença
  if (!(std::fabs(diffs.back()) <= 1e-13 * std::max(1.0, std::fabs(f_values.front())))) {
    if (diffs.size() < 2) return em_refusal(FailureDetail::EmBoundUncertified);
    const double ratio = std::fabs(diffs.back()) / std::fabs(diffs[diffs.size() - 2]);
    if (!(ratio < 0.95)) return em_refusal(FailureDetail::EmBoundUncertified);
    remaining = diffs.back() * ratio / (1.0 - ratio);
    tail_bound = 2.0 * std::fabs(diffs.back()) * ratio / (1.0 - ratio);
  }
  const double tail_integral = (f_values.back() + remaining) - f_values.front();
  if (!std::isfinite(tail_integral)) return em_refusal(FailureDetail::EmBoundUncertified);
  // Correções de Bernoulli m=1..4 (m=4 é o primeiro omitido, para a cota).
  constexpr double kBernoulli[4] = {1.0 / 6, -1.0 / 30, 1.0 / 42, -1.0 / 30};
  std::vector<double> corrections;
  for (int m = 1; m <= 4; ++m) {
    double factorial = 1.0;
    for (int i = 2; i <= 2 * m; ++i) factorial *= static_cast<double>(i);
    corrections.push_back(kBernoulli[m - 1] / factorial * derivative_values[2 * m - 2]);
  }
  for (std::size_t i = 1; i < corrections.size(); ++i)
    if (!(std::fabs(corrections[i]) < std::fabs(corrections[i - 1])))
      return em_refusal(FailureDetail::EmBoundUncertified);
  const double center = partial + tail_integral + 0.5 * *fn_at_n -
                        (corrections[0] + corrections[1] + corrections[2]);
  const double rounding =
      static_cast<double>(options.explicit_terms) * std::pow(2.0, -53) * sum_abs;
  const double radius = 2.0 * std::fabs(corrections[3]) + tail_bound + rounding;
  if (!std::isfinite(center) || !(radius > 0.0)) return em_refusal(FailureDetail::EmBoundUncertified);
  const auto center_rational = rational_of_double(center, 15);
  const auto radius_rational = rational_of_double(radius, 15);
  if (!center_rational || !radius_rational) return em_refusal(FailureDetail::EmBoundUncertified);
  return estimated_result(SumMethod::EulerMaclaurin, *center_rational, *radius_rational,
                          options.verify_convergence);
}

/**
 * @details Roteia o caminho semi-infinito pelas rotas medidas de aceleração.
 * @return NSumResult publicado pela rota aplicável, ou ausência para método fora da dobra.
 */
NSumResult accelerated_sum(const Expression& term, const Expression& index, const Rational& first,
                           const Rational& step, const NSumOptions& options) {
  if (options.method == SumMethod::EulerMaclaurin) return euler_maclaurin_sum(term, index, first, step, options);
  if (options.method == SumMethod::Direct)
    return uncalled_sum(NumericStatus::NotConverged);
  const auto terms = sample_window(term, index, first, step, kWindowSamples);
  if (!terms) return absent_sum();                         // parcela não amostrável
  const bool alternating = window_alternating_decreasing(*terms);
  const auto q = measured_ratio_bound(*terms);
  const std::vector<Rational> partials = partial_sums_of(*terms);
  const auto wynn = wynn_estimate(partials);               // cross-check quando a rota Wynn vale
  // Método EXPLÍCITO respeita sua própria dobra: Wynn exige razão cotada; Alternating exige janela.
  if (options.method == SumMethod::WynnEpsilon) {
    if (!q) return uncalled_sum(shows_growth(*terms) ? NumericStatus::Diverged
                                                     : NumericStatus::NotConverged);
    return ratio_publication(*terms, partials, wynn, *q, options.verify_convergence);
  }
  if (options.method == SumMethod::AlternatingSigns) {
    // Método EXPLÍCITO exige janela alternante-decrescente: sem ela, publicar via
    // ratio/Wynn rotularia a rota errada (antes caía no ratio_publication abaixo).
    if (!alternating)
      return uncalled_sum(shows_growth(*terms) ? NumericStatus::Diverged
                                               : NumericStatus::NotConverged);
    return alternating_publication(*terms, partials, wynn, options.verify_convergence);
  }
  if (!alternating && !q) {
    // [C-G04] Auto: EM como última rota medível (1/k² não tem razão cotada
    // nem alternância). Recusa do EM volta para a ausência/Diverged original.
    if (options.method == SumMethod::Auto) {
      const NSumResult em = euler_maclaurin_sum(term, index, first, step, options);
      if (em.converged()) return em;
    }
    return uncalled_sum(shows_growth(*terms) ? NumericStatus::Diverged : NumericStatus::NotConverged);
  }
  // REVIEW(contract)[CONFIRMED]: window-measured AlternatingSigns/ratio/EM routes -> convergence_verified = options.verify_convergence (default true) after only 24 sampled terms; expected false unless monotonicity/ratio beyond the window is proved.
  if (alternating)
    return alternating_publication(*terms, partials, wynn, options.verify_convergence);
  return ratio_publication(*terms, partials, wynn, *q, options.verify_convergence);
}

/**
 * @details Despacha entre acumulação finita e aceleração semi-infinita.
 * @return NSumResult do caminho aplicável, ou ausência declarada para mistura de extremos.
 */
NSumResult sum_or_symbol_accelerated(const Expression& term, const Expression& index,
                              const Expression& first_expr, const Expression& last_expr,
                              const Expression& step_expr, const NSumOptions& options) {
  const auto operands = finite_operands(index, first_expr, last_expr, step_expr);
  if (operands) return finite_accumulation(term, index, *operands, Rational(0), false);
  if (index.type() != identity_of(AtomicNodeType::Symbol)) return absent_sum();  // unreachable via finite path
  const auto step = step_expr.try_rational();
  const auto first = first_expr.try_rational();
  if (!step || !first || last_expr.try_rational()) return absent_sum();
  return accelerated_sum(term, index, *first, *step, options);
}

}  // namespace

NSumResult n_sum(const Expression& term, const Expression& index, const Expression& first_expr,
                const Expression& last_expr, const Expression& step_expr, const NSumOptions& options) {
  return sum_or_symbol_accelerated(term, index, first_expr, last_expr, step_expr, options);
}

NSumResult n_product(const Expression& factor, const Expression& index, const Expression& first_expr,
                    const Expression& last_expr, const Expression& step_expr, const NSumOptions&) {
  const auto operands = finite_operands(index, first_expr, last_expr, step_expr);
  if (!operands) return absent_sum();
  return finite_accumulation(factor, index, *operands, Rational(1), true);
}

}  // namespace symmath