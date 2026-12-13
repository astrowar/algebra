// Integração numérica — FASE 5b. Ver include/symmath/numeric/integrate.hpp.
//
// Método: Simpson adaptativo recursivo com crítica local |S2-S1|/15 (crítica clássica do erro de
// Simpson). Tudo aqui é AMOSTRA: o valor final vira Rational com casas decimais declaradas (perda
// visível no denominador, D7) e cota Estimated = crítica acumulada + unidade de representação.
// Nenhum caminho devolve Rigorous — prova de integral exige análise, não amostragem.
//
// Singularidades viram DADOS, nunca palpite:
//   * amostra não-finita nas BORDAS do domínio => status Diverged (declaração, não palpite);
//   * amostra não-finita estritamente no INTERIOR => NonIntegrableSingularity + aviso
//     InteriorSingularity;
//   * orçamento/profundidade esgotados => EvaluationLimit/RecursionLimit (+SlowConvergence).
// GAPs declarados: apenas um IteratedRange com bordas racionais constantes (limites dependentes
// como {y,0,x} ficam fora); `breakpoints` não consumidos (ausência declarada quando enviados);
// contorno complexo sem avaliação complexa no núcleo (D28) fica fora desta fase.
#include "symmath/numeric/integrate.hpp"

#include <cmath>
#include <functional>
#include <utility>

#include "num_detail.hpp"
#include "internal/poly_canon.hpp"   // canon_rat_*: aritmética racional compartilhada
#include "internal/trace.hpp"

namespace symmath {

namespace {

using num_detail::rational_of_double;
using num_detail::sample_double;

Rational decimal_unit(long long digits) {
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  return Rational(Integer(1), scale);
}

long long effective_digits(const NumericOptions& options) {
  long long digits = options.goals.accuracy_digits.value_or(options.working_digits);
  if (digits < 1) digits = 1;
  if (digits > 15) digits = 15;   // ilha double: pedir mais gera aviso, nunca silêncio
  return digits;
}

bool precision_capped(const NumericOptions& options) {
  return options.goals.accuracy_digits.value_or(options.working_digits) > 15;
}

// Largura REAL do intervalo [a, b] em double (larguras de painel entram nas fórmulas de Simpson).
double interval_width(const Rational& a, const Rational& b) {
  const auto width = num_detail::rational_to_double(canon_rat_add(b, canon_rat_neg(a)));
  return width.value_or(0.0);
}

Rational halved(const Rational& value) {
  return canon_rat_div(value, Rational(2)).value_or(value);
}

Rational midpoint(const Rational& a, const Rational& b) { return halved(canon_rat_add(a, b)); }

enum class Halt { Ok, Diverged, Singularity, Budget, Depth };

struct QuadKernel {
  std::function<std::optional<double>(const Rational&)> sample;
  double tol_total = 1e-12;
  double total_width = 1.0;
  long long budget = 100000;
  long long max_depth = 256;
  Rational domain_lo;
  Rational domain_hi;
  bool trace = false;   //NumericOptions.record_trace: grava painel/subdivisão no canal de tracing
  double acc = 0.0;
  double err_sum = 0.0;
  long long evaluations = 0;
  Halt halt = Halt::Ok;
};

std::optional<double> finite_sample(QuadKernel& kernel, const Rational& x) {
  const auto value = kernel.sample(x);
  kernel.evaluations++;
  if (!value || !std::isfinite(*value)) return std::nullopt;
  return value;
}

// Onde falhar classifica: tocar a borda do domínio => divergência declarada; interior => singularidade.
void mark_failure(QuadKernel& kernel, const Rational& a, const Rational& b) {
  kernel.halt = (a == kernel.domain_lo || b == kernel.domain_hi) ? Halt::Diverged : Halt::Singularity;
}

// Decisao do painel Simpson no canal de tracing (compila a nada fora do build diagnostico — ver
// docs/trace_design.md): accepted=true => painel aceito pela crítica |S2-S1|/15; senão subdividido.
#if defined(SYMMATH_TRACE) && SYMMATH_TRACE
void trace_panel(const QuadKernel& kernel, const Rational& a, const Rational& b,
                 const Rational& mid, bool accepted, long long depth, double gap) {
  if (!kernel.trace) return;
  const std::string note =
      std::string(accepted ? "painel aceito (critica |S2-S1|/15 <= tol local), profundidade "
                           : "painel subdividido (critica > tol local), profundidade ") +
      std::to_string(depth) + ", gap=" + std::to_string(gap);
  TRACE_STEP(accepted ? "numeric/simpson_accept" : "numeric/simpson_subdivide",
             list({internal::trace_expression(a), internal::trace_expression(b),
                   internal::trace_expression(mid)}),
             Expression(), note);
}
#else
inline void trace_panel(const QuadKernel&, const Rational&, const Rational&, const Rational&,
                        bool, long long, double) {}
#endif

void refine(QuadKernel& kernel, const Rational& a, const Rational& b, double fa, double fm,
            double fb, long long depth) {
  const double width = interval_width(a, b);
  const double s1 = width / 6.0 * (fa + 4.0 * fm + fb);
  const Rational mid = midpoint(a, b);
  const auto fq = finite_sample(kernel, midpoint(a, mid));
  const auto fr = finite_sample(kernel, midpoint(mid, b));
  if (!fq || !fr) { mark_failure(kernel, a, b); return; }
  const double s2 = width / 12.0 * (fa + 4.0 * *fq + 2.0 * fm + 4.0 * *fr + fb);
  const double gap = std::fabs(s2 - s1);
  const double local_tol = kernel.tol_total * width / kernel.total_width;
  if (gap <= 15.0 * local_tol) {
    trace_panel(kernel, a, b, mid, true, depth, gap);
    kernel.acc += s2;
    kernel.err_sum += gap / 15.0;
    return;
  }
  if (kernel.evaluations >= kernel.budget) { kernel.halt = Halt::Budget; return; }
  if (depth >= kernel.max_depth) { kernel.halt = Halt::Depth; return; }
  trace_panel(kernel, a, b, mid, false, depth, gap);
  refine(kernel, a, mid, fa, *fq, fm, depth + 1);
  if (kernel.halt != Halt::Ok) return;
  refine(kernel, mid, b, fm, *fr, fb, depth + 1);
}

Approximation assemble_value(double acc, double err_sum, long long digits) {
  const auto value = rational_of_double(acc, digits);
  const auto err = rational_of_double(std::fabs(err_sum), digits);
  if (!value || !err) return Approximation{};   // magnitude fora da ilha: ausência honesta
  return Approximation{*value, canon_rat_add(*err, decimal_unit(digits)), BoundKind::Estimated};
}

void classify(NIntegrationResult& result, const QuadKernel& kernel, const NumericOptions& options) {
  switch (kernel.halt) {
    case Halt::Ok:
      result.status = NumericStatus::Converged;
      break;
    case Halt::Diverged:
      result.status = NumericStatus::Diverged;
      result.failure = FailureKind::InvalidArgument;
      break;
    case Halt::Singularity:
      result.status = NumericStatus::NonIntegrableSingularity;
      result.warnings.push_back(NumericWarning::InteriorSingularity);
      result.failure = FailureKind::InvalidArgument;
      break;
    case Halt::Budget:
      result.status = NumericStatus::EvaluationLimit;
      result.warnings.push_back(NumericWarning::SlowConvergence);
      result.failure = FailureKind::ResourceLimit;
      break;
    case Halt::Depth:
      result.status = NumericStatus::RecursionLimit;
      result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
      result.failure = FailureKind::ResourceLimit;
      break;
  }
  if (precision_capped(options)) result.warnings.push_back(NumericWarning::GoalAboveWorkingPrecision);
}

NIntegrationResult integrate_kernel(std::function<std::optional<double>(const Rational&)> sample,
                                    const Rational& lo, const Rational& hi,
                                    const NumericOptions& options) {
  NIntegrationResult result;
  const long long digits = effective_digits(options);
  QuadKernel kernel;
  kernel.sample = std::move(sample);
  kernel.tol_total = std::pow(10.0, -static_cast<double>(digits));
  kernel.total_width = interval_width(lo, hi);
  kernel.budget = options.limits.max_evaluations;
  kernel.max_depth = options.limits.max_recursion;
  kernel.domain_lo = lo;
  kernel.domain_hi = hi;
  kernel.trace = options.record_trace;
  const auto fa = finite_sample(kernel, lo);
  const auto fb = finite_sample(kernel, hi);
  if (!fa || !fb) { mark_failure(kernel, lo, hi); classify(result, kernel, options); return result; }
  const auto fm = finite_sample(kernel, midpoint(lo, hi));
  if (!fm) { kernel.halt = Halt::Singularity; classify(result, kernel, options); return result; }
  refine(kernel, lo, hi, *fa, *fm, *fb, 0);
  classify(result, kernel, options);
  if (result.status == NumericStatus::Converged)
    result.value = assemble_value(kernel.acc, kernel.err_sum, digits);
  result.evaluations = kernel.evaluations;
  if (result.status == NumericStatus::Converged) result.failure = FailureKind::None;
  return result;
}

// Amostra expressional: árvore avaliada em ponto racional pela trajetória de amostragem compartilhada.
std::function<std::optional<double>(const Rational&)> expression_sampler(const Expression& integrand,
                                                                         const Expression& var) {
  return [=](const Rational& x) { return sample_double(integrand, var, x); };
}

std::optional<std::pair<Rational, Rational>> constant_bounds(const IteratedRange& range) {
  const auto lo = range.lower.try_rational();
  const auto hi = range.upper.try_rational();
  if (!lo || !hi || !(*lo < *hi)) return std::nullopt;
  return std::make_pair(*lo, *hi);
}

}  // namespace

NIntegrationResult nintegrate(const Expression& integrand, const std::vector<IteratedRange>& ranges,
                              const NIntegrateOptions& options) {
  // Um range de bordas constantes; breakpoints enviados exigem particionamento ainda não implementado.
  if (ranges.size() != 1 || !options.breakpoints.empty()) return NIntegrationResult{};
  const auto bounds = constant_bounds(ranges.front());
  if (!bounds) return NIntegrationResult{};
  return integrate_kernel(expression_sampler(integrand, ranges.front().variable), bounds->first,
                          bounds->second, options);
}

NIntegrationResult nintegrate_black_box(
    const std::function<Numeric(const std::vector<Numeric>&)>& sample_fn,
    const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options) {
  if (ranges.size() != 1 || !options.breakpoints.empty()) return NIntegrationResult{};
  const auto bounds = constant_bounds(ranges.front());
  if (!bounds) return NIntegrationResult{};
  const auto wrapped = [=](const Rational& x) -> std::optional<double> {
    const auto point = num_detail::rational_to_double(x);
    if (!point) return std::nullopt;
    return sample_fn({Numeric{*point}}).value();
  };
  return integrate_kernel(wrapped, bounds->first, bounds->second, options);
}

ComplexApproximation nintegrate_contour(const Expression&, const Expression&,
                                        const std::vector<Expression>&, const NIntegrateOptions&) {
  // Contorno complexo exige avaliação complexa no núcleo (par real/imag sem prova de realidade,
  // D28): ausência declarada em vez de parte real fingida.
  return ComplexApproximation{};
}

}  // namespace symmath