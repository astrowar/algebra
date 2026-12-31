// Integração numérica — FASE 5b. Ver include/symmath/numeric/integrate.hpp.
//
// Método: Simpson adaptativo recursivo com crítica local |S2-S1|/15 (crítica clássica do erro de
// Simpson). Tudo aqui é AMOSTRA: o valor final vira Rational com casas decimais declaradas (perda
// visível no denominador, D7) e cota Estimated = crítica acumulada + unidade de representação.
// Nenhum caminho devolve Rigorous — prova de integral exige análise, não amostragem.
//
// Singularidades viram DADOS, nunca palpite:
//   * amostra NÃO-FINITA nas BORDAS => sonda de assinatura + escada de cortes geométricos (INT-10):
//     se o peso eps·|f(borda±eps)| decai ao longo da escada e os incrementos entre cortes também
//     decaem até a tolerância, o valor impróprio é CERTIFICADO (cota Estimated com cauda limitada
//     pelo último incremento); sinal de polo real (peso congelado, ex. 1/x) ou incrementos que não
//     decaem => Diverged declarado como antes;
//   * amostra NÃO-FINITA (valor calculado em ponto representável) estritamente no INTERIOR =>
//     NonIntegrableSingularity + aviso InteriorSingularity; ponto fora da ilha long long
//     (num/den > long long) é ruído de conversão, NÃO sinal de polo => exaustão de representação
//     classifica como orçamento (BUG-18: nunca alegação de singularidade não-provada);
//   * critério local tem PISO DE RUÍDO: gap ≤ 15·tol·w/W assenta em ulps de arredondamento quando
//     W ≳ 15·tol/eps_double — sem piso, janelas largas subdividem infinitamente por impossibilidade
//     numérica, não por divergência real;
//   * orçamento/profundidade esgotados ou escada sem certificação => EvaluationLimit/RecursionLimit
//     (+SlowConvergence) — ausência honesta na subclasse, jamais palpite.
// GAPs declarados: apenas um IteratedRange com bordas racionais constantes (limites dependentes
// como {y,0,x} ficam fora); `breakpoints` não consumidos (ausência declarada quando enviados);
// contorno complexo sem avaliação complexa no núcleo (D28) fica fora desta fase; bordas com raiz
// integrável profunda (cauda ~√eps acima da tolerância, ex. 1/√(1−x²)) ou oscillatórias ficam fora
// da CERTIFICAÇÃO da escada e permanecem ausência honesta — nunca convergência fingida.
#include "symmath/numeric/integrate.hpp"
#include "internal/ast_args.hpp"
#include "internal/rat_detail.hpp"
#include "symmath/core/machine_precision.hpp"   // tetos/tolerâncias derivam da config única

#include <cmath>
#include <functional>
#include <limits>
#include <utility>

#include "num_detail.hpp"
#include "symmath/numeric/transcendent.hpp"   // [SPRINT-0/DEF-1] transcendental_digits: canal de digitalização já existente
#include "internal/poly_canon.hpp"   // canon_rat_*: aritmética racional compartilhada
#include "internal/gauss_detail.hpp"  // [R6b] aritmética Q(i) dona-única para resíduos
#include "internal/rat_detail.hpp"    // [R6b] integer_lcm para polinômios gaussianos inteiros
#include "internal/trace.hpp"

namespace symmath {

namespace {

using num_detail::rational_of_double;
using num_detail::sample_double;

// Amostrador de ponto racional -> double (nullopt = forma não amostrável; não-finito = sinal).
// perf(size) C1: ponteiro-de-função+contexto no lugar de std::function — os dois produtores
// (expressional e caixa-preta) viviam sendo empacotados em type-erasure com captura além do SBO;
// aqui o dispatch é direto, a chamada é idêntica e não há alocação por amostrador. Chamadores:
// APENAS n_integrate/n_integrate_black_box neste TU (linkage interna; uso síncrono => ctx vivo).
struct Sampler {
  using Fn = std::optional<double> (*)(const void*, const Rational&);
  Fn call = nullptr;
  const void* ctx = nullptr;
  std::optional<double> operator()(const Rational& x) const { return call(ctx, x); }
};

// INT-10 (escada de cortes para singularidade de borda): cortes eps_k = width/4^k ancorados na borda
// não avaliável; Simpson adaptativo em cada nível só vê pontos FINITOS. Critério documentado:
//   * sonda de assinatura: peso eps·|f(borda±eps)| deve decair entre os degraus 2 e PROBE_LEVELS
//     (log: eps·ln(eps)->0; raízes: eps^(1-a)->0; polo 1/x: peso CONGELADO => Diverged imediato);
//   * certificação por extrapolação geométrica: a classe logarítmica produz incrementos
//     d_k = acc_k − acc_(k−1) DECAIGEM GEOMÉTRICA estável (mesmo sinal, razão < DECAY_GATE); quando
//     |d_k| cai abaixo do gatilho, a cauda restante é somada como série quase geométrica: valor_final
//     = acc_k + d_k·ρ/(1−ρ), com ρ = d_k/d_(k−1). Cota declarada = EXTRAP_SAFETY·|d_k|·ρ²/(1−ρ)
//     + crítica acumulada do último nível (Estimated, nunca Rigorous);
//   * cada nível roda com tol >= EDGE_LEVEL_TOL: refinar além disto só custa caro e mede ruído;
//   * incrementos não decrescentes (ou de sinal alternado) duas vezes seguidas => divergência
//     DECLARADA (semântica antiga preservada para polos reais);
//   * escada esgotada sem certificação => Budget/EvaluationLimit (ausência honesta; gap nomeado:
//     raízes profundas, caudas ~√eps de razão ~0.7 e incrementos acima do gatilho em MAX_SCAN_LEVEL).
constexpr int PROBE_LEVELS = 4;            // degraus da sonda de assinatura (compara steps 4 vs 2)
constexpr int MAX_SCAN_LEVEL = 13;         // teto da escada: width/4^13 ≈ 6e-9·width
constexpr double PROBEGATE_DECAY = 0.6;    // decaimento mínimo do peso eps·|f| entre degraus da sonda
constexpr double DECAY_GATE = 0.8;         // razão máxima do incremento por nível para extrapolar
// [PRECISAO-MAQUINA — DESVIO DOCUMENTADO docs/machine_precision.md] Estas DUAS são calibração de
// custo/ruído do pipeline Simpson do mundo de referência (não limiar de correção): derivação
// proporcional para binary32 exigiria recalibração de port — ficam literais até lá.
constexpr double EDGE_LEVEL_TOL = 1e-9;    // Simpson dos níveis: não mais fino que isto (custo/ruído)
constexpr double EDGE_CERT_TRIGGER = 1e-6; // gatilho: |incremento| <= trigger·width para extrapolar
constexpr double EXTRAP_SAFETY = 4.0;      // folga da cota sobre a cauda geométrica prevista
constexpr int STALL_LIMIT = 2;             // incrementos Sem progresso duas vezes => Diverged

/**
 * @details Verifica se a meta de precisão excede a precisão de trabalho da máquina.
 * @return true quando accuracy_digits ou working_digits ultrapassa machine_working_digits().
 */
bool precision_capped(const NumericOptions& options) {
  return options.goals.accuracy_digits.value_or(options.working_digits) > machine_working_digits();
}

/**
 * @details Calcula a largura do intervalo [a, b] em double.
 * @return Largura b - a, ou 0.0 quando não convertível.
 */
double interval_width(const Rational& a, const Rational& b) {
  const auto width = num_detail::rational_to_double(canon_rat_add(b, canon_rat_neg(a)));
  return width.value_or(0.0);
}

/**
 * @details Calcula o ponto médio racional de a e b.
 * @return Meio exato de a e b.
 */
Rational midpoint(const Rational& a, const Rational& b) { return detail::rat_half(canon_rat_add(a, b)); }

enum class Halt { Ok, Diverged, Singularity, Budget, Depth };

struct QuadKernel {
  std::function<std::optional<double>(const Rational&)> sample;
  double tol_total = machine_default_tolerance();   // default derivado da config (1e-12 no binary64)
  double total_width = 1.0;
  long long budget = 100000;
  long long max_depth = 256;
  Rational domain_lo;
  Rational domain_hi;
  bool ladder = false;      // modo INT-10: falha de amostra vira AUSÊNCIA honesta, não classificação
  bool rep_exhausted = false;  // amostra falhou EM PONTO fora da ilha long long: ausência de recurso,
                               // jamais alegação de polo (BUG-18)
  bool trace = false;   //NumericOptions.record_trace: grava painel/subdivisão no canal de tracing
  double acc = 0.0;
  double err_sum = 0.0;
  long long evaluations = 0;
  Halt halt = Halt::Ok;
  // SHC-176: evidência-de-subflow — painéis aceitos por gap=0 cujas TRES amostras são exatamente
  // zero contribuem span cego (massa-não-amostrada invisível à crítica local); saw_nonzero marca
  // se TODA a trajetória só viu zeros (vacuidade-de-evidência que invalida 'Converged+cota-apertada').
  double zero_span = 0.0;
  bool saw_nonzero = false;
};

/**
 * @details Amostra um ponto finito, contando a avaliação no kernel.
 * @param x ponto racional a amostrar.
 * @return Valor finito amostrado, ou std::nullopt para amostra ausente ou não finita.
 * @note Pontos fora da ilha long long marcam exaustão de representação, não singularidade.
 */
std::optional<double> finite_sample(QuadKernel& kernel, const Rational& x) {
  const auto value = kernel.sample(x);
  kernel.evaluations++;
  if (!value || !std::isfinite(*value)) {
    // Ponto fora da ilha de representação (num/den > long long): a "amostra" é NaN de conversão,
    // não sinal de polo — marca exaustão para mark_failure classificar como orçamento (ausência
    // honesta), nunca como alegação de singularidade.
    if (!value || !x.numerator().fits_long_long() || !x.denominator().fits_long_long())
      kernel.rep_exhausted = true;
    return std::nullopt;
  }
  return value;
}

/**
 * @details Classifica uma falha de amostra na borda ou no interior do domínio.
 * @note Na escada de borda ou fora da ilha long long, classifica como orçamento, não polo.
 */
void mark_failure(QuadKernel& kernel, const Rational& a, const Rational& b) {
  if (kernel.ladder || kernel.rep_exhausted) { kernel.halt = Halt::Budget; return; }
  // REVIEW(defect)[LIKELY]: a non-finite sample at an interior quarter-point of the first/last panel (a == domain_lo or b == domain_hi, but the sample is not the edge) -> Halt::Diverged; expected Singularity for an interior point, per the header's interior rule.
  kernel.halt = (a == kernel.domain_lo || b == kernel.domain_hi) ? Halt::Diverged : Halt::Singularity;
}

/**
 * @details Registra no canal de tracing a decisão de aceitar ou subdividir um painel Simpson.
 * @param accepted indica se o painel foi aceito pela crítica local.
 * @param depth profundidade da subdivisão.
 * @param gap diferença entre as estimativas de Simpson.
 * @note Compila para nada fora do build de tracing.
 */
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

/**
 * @details Refina um painel de Simpson adaptativo, aceitando-o ou subdividindo-o.
 * @param depth profundidade atual da subdivisão.
 * @note Atualiza kernel.acc, kernel.err_sum e kernel.halt; respeita orçamento e profundidade máximos.
 */
void refine(QuadKernel& kernel, const Rational& a, const Rational& b, double fa, double fm,
            double fb, long long depth) {
  const double width = interval_width(a, b);
  const double s1 = width / 6.0 * (fa + 4.0 * fm + fb);
  const Rational mid = midpoint(a, b);
  const auto fq = finite_sample(kernel, midpoint(a, mid));
  const auto fr = finite_sample(kernel, midpoint(mid, b));
  if (!fq || !fr) { mark_failure(kernel, a, b); return; }
  if (fa != 0.0 || fm != 0.0 || fb != 0.0 || *fq != 0.0 || *fr != 0.0) kernel.saw_nonzero = true;
  const double s2 = width / 12.0 * (fa + 4.0 * *fq + 2.0 * fm + 4.0 * *fr + fb);
  const double gap = std::fabs(s2 - s1);
  const double local_tol = kernel.tol_total * width / kernel.total_width;
  // Piso de ruído (BUG-18): s1/s2 assentam em ulps de arredondamento (~eps·|f|·width); com tol
  // distribuída por largura (15·tol·w/W), janelas largas exigem precisão ABAIXO do ruído =>
  // critério insatisfatível e subdivisão infinita. Aceitar dentro do ruído mantém a cota honesta:
  // err_sum continua somando gap/15 de cada painel aceito.
  const double noise_floor = 8.0 * machine_eps() * width *
                             (std::fabs(fa) + std::fabs(fm) + std::fabs(fb));
  if (gap <= 15.0 * local_tol || gap <= noise_floor) {
    trace_panel(kernel, a, b, mid, true, depth, gap);
    kernel.acc += s2;
    kernel.err_sum += gap / 15.0;
    // Painel TODO-ZERO aceito: S1=S2=0 torna a crítica vacilmente-verdadeira; registra o span cego
    // para o guard-de-massa pós-convergência em integrate_kernel (SHC-176).
    if (fa == 0.0 && fm == 0.0 && fb == 0.0) kernel.zero_span += width;
    return;
  }
  if (kernel.evaluations >= kernel.budget) { kernel.halt = Halt::Budget; return; }
  if (depth >= kernel.max_depth) { kernel.halt = Halt::Depth; return; }
  trace_panel(kernel, a, b, mid, false, depth, gap);
  refine(kernel, a, mid, fa, *fq, fm, depth + 1);
  if (kernel.halt != Halt::Ok) return;
  refine(kernel, mid, b, fm, *fr, fb, depth + 1);
}

/**
 * @details Monta uma Approximation Estimated a partir do acumulado e da soma de erros.
 * @param digits dígitos de digitalização do valor e do erro.
 * @return Approximation com valor, erro mais unidade decimal e BoundKind::Estimated, ou default quando fora da ilha.
 */
Approximation assemble_value(double acc, double err_sum, long long digits) {
  const auto value = rational_of_double(acc, digits);
  const auto err = rational_of_double(std::fabs(err_sum), digits);
  if (!value || !err) return Approximation{};   // magnitude fora da ilha: ausência honesta
  return Approximation{*value, canon_rat_add(*err, num_detail::decimal_unit(digits)), BoundKind::Estimated};
}

/**
 * @details Classifica um halt em status, falha e avisos de um resultado novo.
 * @param options opções usadas para verificar meta acima da precisão de trabalho.
 * @return NIntegrationResult com status/falha/avisos para o halt dado.
 */
NIntegrationResult classify(Halt halt, const NumericOptions& options) {
  NIntegrationResult result;
  switch (halt) {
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
  return result;
}

/**
 * @details Calcula o corte exato width / 4^level da escada.
 * @return Corte racional exato para o nível dado.
 */
Rational cut_at(const Rational& width, int level) {
  const Rational divisor(Integer(4).pow(static_cast<unsigned>(level)));
  return canon_rat_div(width, divisor).value_or(Rational());
}

// Resultado de uma sonda de borda: decaimento confirmado e amostras consumidas (também
// quando a sonda falha, para que o chamador reporte o gasto exato).
struct ProbeOutcome {
  bool ok = false;
  long long spent = 0;
};

/**
 * @details Sonda o decaimento do peso eps·|f| ao longo da escada numa borda.
 * @param up indica se a sonda vai para dentro a partir da borda.
 * @return ProbeOutcome com ok quando o peso decae o suficiente entre os degraus da sonda
 *         e o número de amostras consumidas, inclusive numa falha precoce.
 */
ProbeOutcome probe_side(const Sampler& sample, const Rational& edge, const Rational& width,
                        bool up, double width_d) {
  ProbeOutcome outcome;
  double at_two = 0.0, at_gate = 0.0;
  for (int step = 1; step <= PROBE_LEVELS; ++step) {
    const Rational shift = up ? cut_at(width, step) : canon_rat_neg(cut_at(width, step));
    auto value = sample(canon_rat_add(edge, shift));
    outcome.spent++;
    if (!value || !std::isfinite(*value)) return outcome;
    const double weight = std::fabs(*value) * (width_d / std::pow(4.0, step));
    if (step == 2) at_two = weight;
    if (step == PROBE_LEVELS) at_gate = weight;
  }
  outcome.ok = at_gate <= PROBEGATE_DECAY * at_two;
  return outcome;
}

/**
 * @details Verifica a assinatura de decaimento nas bordas ruins do intervalo.
 * @return ProbeOutcome com ok quando todas as bordas ruins sondadas decaem e o gasto total
 *         de amostras, inclusive quando uma sonda falha e a outra nem é tentada.
 */
ProbeOutcome edge_signature_ok(const Sampler& sample, const Rational& lo, const Rational& hi,
                               const Rational& width, bool lo_bad, bool hi_bad) {
  ProbeOutcome total;
  const double width_d = interval_width(lo, hi);
  if (lo_bad) {
    const ProbeOutcome side = probe_side(sample, lo, width, true, width_d);
    total.spent += side.spent;
    if (!side.ok) return total;
  }
  if (hi_bad) {
    const ProbeOutcome side = probe_side(sample, hi, width, false, width_d);
    total.spent += side.spent;
    if (!side.ok) return total;
  }
  total.ok = true;
  return total;
}

/**
 * @details Inicializa o kernel de Simpson adaptativo sobre [lo, hi].
 * @return QuadKernel configurado com tolerância, orçamento, profundidade e domínio.
 */
QuadKernel init_kernel(const Sampler& sample, const Rational& lo, const Rational& hi,
                       const NumericOptions& options) {
  QuadKernel kernel;
  kernel.sample = sample;
  kernel.tol_total = std::pow(10.0, -static_cast<double>(num_detail::effective_digits(options)));
  kernel.total_width = interval_width(lo, hi);
  kernel.budget = options.limits.max_evaluations;
  kernel.max_depth = options.limits.max_recursion;
  kernel.domain_lo = lo;
  kernel.domain_hi = hi;
  kernel.trace = options.record_trace;
  return kernel;
}

struct LevelRun { Halt halt = Halt::Ok; double acc = 0.0; double err = 0.0; long long evals = 0; };

/**
 * @details Executa um degrau da escada entre os cortes do nível dado.
 * @return LevelRun com halt, acumulado, erro e avaliações do degrau.
 */
LevelRun run_level(const Sampler& sample, const Rational& lo, const Rational& hi, int level,
                   bool cut_lo, bool cut_hi, long long spent, double level_tol,
                   const NumericOptions& options) {
  LevelRun run;
  const Rational eps = cut_at(canon_rat_add(hi, canon_rat_neg(lo)), level);
  const Rational a = cut_lo ? canon_rat_add(lo, eps) : lo;
  const Rational b = cut_hi ? canon_rat_add(hi, canon_rat_neg(eps)) : hi;
  QuadKernel kernel = init_kernel(sample, a, b, options);
  kernel.tol_total = level_tol;
  kernel.ladder = true;
  kernel.budget = options.limits.max_evaluations - spent;
  if (kernel.budget <= 0) { run.halt = Halt::Budget; return run; }
  const auto fa = finite_sample(kernel, a);
  const auto fb = finite_sample(kernel, b);
  if (!fa || !fb) { run.halt = Halt::Budget; run.evals = kernel.evaluations; return run; }
  const auto fm = finite_sample(kernel, midpoint(a, b));
  if (!fm) { run.halt = Halt::Budget; run.evals = kernel.evaluations; return run; }
  refine(kernel, a, b, *fa, *fm, *fb, 0);
  run.halt = kernel.halt; run.acc = kernel.acc; run.err = kernel.err_sum; run.evals = kernel.evaluations;
  return run;
}

struct ScanVerdict {
  Halt halt = Halt::Budget;   // padrão honesto: escada esgotada sem certificação
  double acc = 0.0;           // valor final já com correção geométrica aplicada
  double tail = 0.0;          // cota da cauda prevista pela série quase geométrica
  double inner_err = 0.0;     // crítica acumulada Simpson do último nível
  long long evals = 0;
};

// Passo certificado da escada: incrementos de MESMO SINAL com razão estável < DECAY_GATE e magnitude
// abaixo do gatilho => a cauda até o limite é a série quase geométrica d·ρ/(1−ρ); o resíduo (curvatura
// da razão) fica cotado em EXTRAP_SAFETY·|d|·ρ²/(1−ρ). Nunca certificado => certified=false.
struct LadderStep { bool certified = false; double correction = 0.0; double residual = 0.0; };

/**
 * @details Avalia se um incremento da escada certifica a cauda geométrica.
 * @param trigger limite de magnitude para certificar.
 * @return LadderStep com correção e resíduo quando certificado, ou certificado falso.
 */
LadderStep ladder_step(double delta, double prev_delta, double trigger) {
  LadderStep step;
  const double mag = std::fabs(delta);
  if (mag > trigger || delta * prev_delta <= 0.0) return step;   // sinal alternado: sem modelo
  const double rho = delta / prev_delta;                         // positiva por construção acima
  if (rho > DECAY_GATE) return step;
  step.certified = true;
  step.correction = delta * rho / (1.0 - rho);
  step.residual = EXTRAP_SAFETY * mag * rho * rho / (1.0 - rho);
  return step;
}

/**
 * @details Percorre a escada de cortes até certificar a integral ou esgotar o teto.
 * @return ScanVerdict com acumulado corrigido, cauda, erro interno e avaliações.
 */
ScanVerdict scan_ladder(const Sampler& sample, const Rational& lo, const Rational& hi,
                        const NumericOptions& options, bool lo_bad, bool hi_bad, long long spent) {
  ScanVerdict verdict;
  const double user_tol = std::pow(10.0, -static_cast<double>(num_detail::effective_digits(options)));
  const double level_tol = std::max(user_tol, EDGE_LEVEL_TOL);
  const double trigger = interval_width(lo, hi) * std::max(user_tol, EDGE_CERT_TRIGGER);
  double prev_acc = 0.0, prev_delta = 0.0;
  int stagnant = 0;
  bool have_prev = false;
  for (int level = PROBE_LEVELS + 1; level <= MAX_SCAN_LEVEL; ++level) {
    const LevelRun run = run_level(sample, lo, hi, level, lo_bad, hi_bad, spent, level_tol, options);
    spent += run.evals;
    if (run.halt != Halt::Ok) { verdict.halt = run.halt; verdict.evals = spent; return verdict; }
    if (!have_prev) { prev_acc = run.acc; have_prev = true; continue; }
    const double delta = run.acc - prev_acc;
    const LadderStep step = ladder_step(delta, prev_delta, trigger);
    if (step.certified)
      return ScanVerdict{Halt::Ok, run.acc + step.correction, step.residual, run.err, spent};
    stagnant = std::fabs(delta) >= std::fabs(prev_delta) ? stagnant + 1 : 0;
    if (stagnant >= STALL_LIMIT) { verdict.halt = Halt::Diverged; verdict.evals = spent; return verdict; }
    prev_acc = run.acc;
    prev_delta = delta;
  }
  verdict.evals = spent;
  return verdict;
}

/**
 * @details Monta o resultado divergente com o número de amostras consumidas.
 * @param spent amostras já consumidas.
 * @return NIntegrationResult com status Diverged e falha InvalidArgument.
 */
NIntegrationResult diverged_result(long long spent) {
  NIntegrationResult result;
  result.status = NumericStatus::Diverged;
  result.failure = FailureKind::InvalidArgument;
  result.evaluations = spent;
  return result;
}

/**
 * @details Integra por escada de cortes a partir de uma borda não avaliável.
 * @return NIntegrationResult com o valor certificado quando a escada converge, ou ausência declarada.
 */
NIntegrationResult edge_scan_result(Sampler sample, const Rational& lo, const Rational& hi,
                                    const NumericOptions& options, bool lo_bad, bool hi_bad) {
  const Rational width = canon_rat_add(hi, canon_rat_neg(lo));
  const ProbeOutcome signature = edge_signature_ok(sample, lo, hi, width, lo_bad, hi_bad);
  if (!signature.ok) return diverged_result(signature.spent);
  const ScanVerdict verdict = scan_ladder(sample, lo, hi, options, lo_bad, hi_bad, signature.spent);
  NIntegrationResult result = classify(verdict.halt, options);
  if (verdict.halt == Halt::Ok) {
    result.value = assemble_value(verdict.acc, verdict.tail + verdict.inner_err, num_detail::effective_digits(options));
    // assemble_value falho (magnitude fora da ilha 1e12) devolve Approximation{} —
    // publicar Converged com zero-mágico seria a mentira que trustworthy() existe p/ barrar.
    if (result.value.trustworthy()) {
      result.failure = FailureKind::None;
    } else {
      result.status = NumericStatus::GoalNotReached;
      result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
      result.failure = FailureKind::ResourceLimit;
    }
  }
  result.evaluations = verdict.evals;
  return result;
}

/**
 * @details Integra por Simpson adaptativo sobre [lo, hi].
 * @param expr_face indica se a face é expressional, para o guard de massa.
 * @param lo_shift cota de digitalização da borda inferior.
 * @param hi_shift cota de digitalização da borda superior.
 * @return NIntegrationResult com valor Estimated quando converge, ou status de ausência declarada.
 */
NIntegrationResult integrate_kernel(Sampler sample, const Rational& lo, const Rational& hi,
                                    const NumericOptions& options, bool expr_face = false,
                                    double lo_shift = 0.0, double hi_shift = 0.0) {
  QuadKernel kernel = init_kernel(sample, lo, hi, options);
  const auto fa = finite_sample(kernel, lo);
  const auto fb = finite_sample(kernel, hi);
  if (!fa || !fb) return edge_scan_result(std::move(sample), lo, hi, options, !fa, !fb);
  /* [SPRINT-0/DEF-1] Custo da digitalização de borda entra na cota Estimada como DADO:
   * |f(borda)|·δ por extremidade (witness R5; δ = achieved_error + quantização conservadora).
   * Bordas racionais têm δ = 0 => caminho byte-a-byte idêntico ao vigente. */
  if (lo_shift != 0.0 || hi_shift != 0.0)
    kernel.err_sum += std::fabs(*fa) * lo_shift + std::fabs(*fb) * hi_shift;
  const auto fm = finite_sample(kernel, midpoint(lo, hi));
  if (!fm) {
    // Polo real (valor inf em ponto representável) => Singularity; ponto fora da ilha long long
    // => exaustão de representação (orçamento), jamais singularidade alegada (BUG-18).
    kernel.halt = kernel.rep_exhausted ? Halt::Budget : Halt::Singularity;
    return classify(kernel.halt, options);
  }
  refine(kernel, lo, hi, *fa, *fm, *fb, 0);
  NIntegrationResult result = classify(kernel.halt, options);
  if (result.status == NumericStatus::Converged) {
    // SHC-176 GUARD-DE-MASSA: convergência por vacuidade — toda a trajetária amostrou EXATAMENTE
    // zero e há span-aceito-cego (medido c33: ∫₋₁₀¹⁰e^(−10000(x−½)²)dx publicava 0±1-unit com
    // verdade √(π/10000)≈0.0177 FORA-da-cota; defecto-motivador-citado-em-value.hpp:5-12). Sem UMA
    // amostra-nonzero não há evidência-positive-de-forma: 'Converged'+cota-apertada seria status>
    // provado. Downgrade-honesto-com-tipos-existing: ausência (valor não-assemblado; trustworthy()
    // ==false) + GoalNotReached + aviso ConvergenceNotVerified — nunca número errado publicado.
    // Limitação-registrada: pico-parcialmente-amostrado (≥1 nonzero na trajetória) segue no caminho
    // atual; breakpoints-do-usuário seguiriam como fecho mas são feature-nova-fora-deste-lote.
    // REVIEW(defect)[LIKELY]: all-zero sampling guard applies only when expr_face is true, so n_integrate_black_box on a narrow spike missed by every sample publishes Converged 0 with a tight Estimated error; expected the same mass guard on the black-box path (or a documented reason it is unsafe there).
    if (expr_face && !kernel.saw_nonzero && kernel.zero_span > 0.0) {
      result.status = NumericStatus::GoalNotReached;
      result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
      result.failure = FailureKind::ResourceLimit;
    } else {
      result.value = assemble_value(kernel.acc, kernel.err_sum, num_detail::effective_digits(options));
      if (result.value.trustworthy()) {
        result.failure = FailureKind::None;
      } else {
        // assemble_value falho (magnitude fora da ilha): ausência, nunca Converged+zero.
        result.status = NumericStatus::GoalNotReached;
        result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
        result.failure = FailureKind::ResourceLimit;
      }
    }
  }
  result.evaluations = kernel.evaluations;
  return result;
}

// Amostra expressional: árvore avaliada em ponto racional pela trajetória de amostragem compartilhada.
struct ExprProbe {
  const Expression* integrand;
  const Expression* var;
};

/**
 * @details Amostra o integrando expressional no ponto racional dado via contexto.
 * @return Valor amostrado em double, ou std::nullopt quando não amostrável.
 */
std::optional<double> expr_probe(const void* ctx, const Rational& x) {
  const auto* p = static_cast<const ExprProbe*>(ctx);
  return sample_double(*p->integrand, *p->var, x);
}

// [SPRINT-0/DEF-1] Borda RACIONAL ou DIGITIZADA (pi/e puros) antes da quadratura.
// Antes deste lote, constant_bounds exigia try_rational nas duas bordas e n_integrate(x,x,0,pi)
// devolvia NotConverged/NotSupported embora transcendental_digits(já) digitalize pi/e com witness
// (canal numv). Agora a borda passa pelo MESMO caminho de digitalização; o desvio honesto
// δ = achieved_error(digitalização) + quantização decimal conservadora viaja como RÁDIO Adicional
// na cota Estimada (|f(borda)|·δ por extremidade — witness R5), e BoundaryDigitized rotula o
// resultado. Bordas racionais seguem o caminho EXATO byte-a-byte (δ = 0, nenhum aviso novo).
struct DigitizedBounds {
  Rational lo;
  Rational hi;
  double lo_shift = 0.0;   // cota de |borda_verdadeira − borda_digitalizada| em lo (0 = exata)
  double hi_shift = 0.0;
  bool transcendental = false;
};

struct DigitizedBound {
  Rational value;
  double shift = 0.0;  // cota de |borda_verdadeira − borda_digitalizada| (0 = exata)
  bool transcendental = false;
};

/**
 * @details Digitaliza uma borda racional ou constante pi/e pura.
 * @param digits dígitos de digitalização.
 * @return DigitizedBound com valor, testemunha de deslocamento e flag transcendente, ou std::nullopt para forma composta ou fora da ilha.
 */
std::optional<DigitizedBound> digitize_approximate_bound(const Expression& edge, long long digits) {
  const auto exact = edge.try_rational();
  if (exact) return DigitizedBound{*exact, 0.0, false};   // caminho exato vigente: intocado
  if (edge.type() == identity_of(NumericNodeType::Approximate)) {
    const auto quantized = num_detail::rational_of_double(edge.numeric_payload(), digits);
    if (!quantized) return std::nullopt;
    const double quantization = 1.0 / std::pow(10.0, static_cast<double>(digits));
    // REVIEW(contract)[LIKELY]: an Approximate (machine double) bound is returned with transcendental = true, so n_integrate adds BoundaryDigitized; expected a distinct label or transcendental = false, since no pi/e digitization happened.
    return DigitizedBound{*quantized, quantization, true};  // valor double já aproximado
  }
  const TranscendentDigits td = transcendental_digits(edge, digits);
  if (!td.available) return std::nullopt;          // composto (pi*e…) etc.: recusa nomeada própria
  const auto quantized = num_detail::rational_of_double(td.value, digits);
  if (!quantized) return std::nullopt;             // fora da ilha de representação: ausência honesta
  // δ conservador: resto da série + erro de representação (ambos medidos em Q EXATO pela infra)
  // + um inteiro da unidade decimal (llround do passo de quantização arredonda para cima).
  const double quantization = 1.0 / std::pow(10.0, static_cast<double>(digits));
  return DigitizedBound{*quantized, td.achieved_error + quantization, true};
}

/**
 * @details Digitaliza as duas bordas constantes de uma faixa iterada.
 * @return DigitizedBounds com bordas e testemunhas de deslocamento, ou std::nullopt quando inválido ou invertido.
 */
std::optional<DigitizedBounds> constant_bounds(const IteratedRange& range, long long digits) {
  const auto lo = digitize_approximate_bound(range.lower, digits);
  const auto hi = digitize_approximate_bound(range.upper, digits);
  if (!lo || !hi || !(lo->value < hi->value)) return std::nullopt;
  return DigitizedBounds{lo->value, hi->value, lo->shift, hi->shift, lo->transcendental || hi->transcendental};
}

}  // namespace

// [SPRINT-2/L2] Forward declaration da fatia multidimensional (definição mais abaixo com
// linkage interno; chamada a partir das duas portas públicas).
namespace {
NIntegrationResult n_integrate_ndim(const Expression& integrand,
                                    const std::function<Numeric(const std::vector<Numeric>&)>* black_box,
                                    const std::vector<IteratedRange>& ranges,
                                    const NIntegrateOptions& options);
}  // namespace

NIntegrationResult n_integrate(const Expression& integrand, const std::vector<IteratedRange>& ranges,
                              const NIntegrateOptions& options) {
  // Um range de bordas constantes; breakpoints enviados exigem particionamento ainda não implementado.
  if (ranges.size() == 1 && options.breakpoints.empty()) {
    const auto bounds = constant_bounds(ranges.front(), num_detail::effective_digits(options));
    if (!bounds) return NIntegrationResult{};
    // Caminho-exato aditivo (precedente-casa 'zero exato verificável por substituição direta'): o
    // integrando LITERALMENTE-zero converge a 0 sem amostragem — preserva a face legítima ∫0 contra
    // o guard-de-massa SHC-176, que degrada apenas quadraturas SEM evidência-positive-de-forma.
    const auto exact_zero = integrand.try_rational();
    if (exact_zero && exact_zero->is_zero()) {
      NIntegrationResult result;
      result.status = NumericStatus::Converged;
      result.value = assemble_value(0.0, 0.0, num_detail::effective_digits(options));
      result.failure = FailureKind::None;
      return result;
    }
    const ExprProbe probe{&integrand, &ranges.front().variable};
    NIntegrationResult result = integrate_kernel(Sampler{&expr_probe, &probe}, bounds->lo,
                            bounds->hi, options, /*expr_face=*/true,
                            bounds->lo_shift, bounds->hi_shift);
    /* [SPRINT-0/DEF-1] rótulo COMO DADO: a fronteira foi digitalizada (pi/e) — o consumidor vê
     * BoundaryDigitized em warnings e nunca confunde com intervalo de bordas racionais exatas. */
    if (bounds->transcendental)
      result.warnings.push_back(NumericWarning::BoundaryDigitized);
    return result;
  }
  /* [SPRINT-2/L2] MULTIDIMENSÃO (ranges.size() != 1): porta generalizada por quadratura adaptativa
   * aninhada; o caminho 1D acima permanece BYTE-A-BYTE idêntico ao vigente (mesmo código). */
  return n_integrate_ndim(integrand, nullptr, ranges, options);
}

namespace {
struct BbProbe {
  const std::function<Numeric(const std::vector<Numeric>&)>* fn;
};
/**
 * @details Amostra a função caixa-preta no ponto racional dado via contexto.
 * @return Valor amostrado em double, ou std::nullopt quando o ponto não converte ou a amostra é ausente.
 */
std::optional<double> bb_probe(const void* ctx, const Rational& x) {
  const auto* p = static_cast<const BbProbe*>(ctx);
  const auto point = num_detail::rational_to_double(x);
  if (!point) return std::nullopt;
  return (*p->fn)({Numeric{*point}}).value();
}

// Forward declarations da fatia [SPRINT-2/L2] (definições no bloco multidimensional abaixo):
// expressional passa o integrando; caixa-preta passa o callback do chamador (null um dos dois).
NIntegrationResult n_integrate_ndim(const Expression& integrand,
                                    const std::function<Numeric(const std::vector<Numeric>&)>* black_box,
                                    const std::vector<IteratedRange>& ranges,
                                    const NIntegrateOptions& options);
}  // namespace

NIntegrationResult n_integrate_black_box(
    const std::function<Numeric(const std::vector<Numeric>&)>& sample_fn,
    const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options) {
  if (ranges.size() == 1 && options.breakpoints.empty()) {
    const auto bounds = constant_bounds(ranges.front(), num_detail::effective_digits(options));
    if (!bounds) return NIntegrationResult{};
    // Mesma trajetória do wrapper anterior: ponto -> double, nulo se não amostrável, .value() senão.
    const auto probe = BbProbe{&sample_fn};
    NIntegrationResult result = integrate_kernel(Sampler{&bb_probe, &probe}, bounds->lo,
                            bounds->hi, options, /*expr_face=*/false,
                            bounds->lo_shift, bounds->hi_shift);
    if (bounds->transcendental)
      result.warnings.push_back(NumericWarning::BoundaryDigitized);
    return result;
  }
  /* [SPRINT-2/L2] MULTIDIMENSIONAL: o callback recebe o PONTO COMPLETO (todas as coordenadas já
   * vinculadas), como a assinatura publica — mesma disciplina do dispatch expressional acima. */
  return n_integrate_ndim(Expression(), &sample_fn, ranges, options);
}

/* [SPRINT-2/L2] ---- n_integrate MULTIDIMENSIONAL: quadratura adaptativa ANINHADA por dimensão ----
 *
 * MÉTODO (decisão D-S2L-2 em evidence/sprint2lib_progress.md): Fubini-consistente — cada dimensão roda
 * seu próprio Simpson adaptativo sobre faixas já vinculadas; o painel externo de uma dimensão usa
 * como amostra o valor da integral INTERNA computada nas coordenadas parciais. PRODUTO TENSORIAL
 * de grade foi REJEITADO de propósito: ele não expressa faixas dependentes ({y∈[0,x]}), exatamente
 * o caso que a porta simbólica já cobre — a face numérica precisa cobrir o MESMO domínio.
 * Custo multipera com a profundidade; o budget max_evaluations é GLOBAL entre níveis (esgotado =>
 * ausência honesta, jamais convergência fingida) e o teto declarado de dimensões é
 * MAX_ITERATED_DIMS (profundidade de pilha × custo produtivo fora do orçamento implícito).
 *
 * REUSO sem segunda verdade: painéis = QuadKernel/refine/integrate_kernel vigentes; bordas
 * Constantes passam pelo MESMO digitize_approximate_bound do caminho 1D (witness δ na cota); bordas
 * dependentes são avaliadas EXATAMENTE em Q pelas coordenadas já amostradas (canon_rat_add/mul e
 * exact_power — a mesma base aritmética do módulo); classificação pela tabela classify() vigente.
 * Limitações declaradas (não-silenciosas): bordas compostas transcendentes (pi·x) e formas Fn em
 * borda ficam fora (ausência estruturada); o guard-de-massa SHC-176 segue valendo no caminho 1D /
 * nível mais interno conforme a face — níveis intermediários mantêm o comportamento corrente do
 * núcleo (registrado em evidence/sprint2lib_progress.md).
 */
namespace {

// Teto declarado de dimensões iteradas: acima disso a ausência é estrutural, nunca estouro de pilha
// ou de orçamento por surpresa.
constexpr std::size_t MAX_ITERATED_DIMS = 8;

/**
 * @details Atribui um posto de severidade ao halt da integração.
 * @return Posto crescente de Ok até Diverged.
 */
int halt_rank(Halt halt) {
  switch (halt) {
    case Halt::Ok: return 0;
    case Halt::Budget: return 1;
    case Halt::Depth: return 2;
    case Halt::Singularity: return 3;
    case Halt::Diverged: return 4;
  }
  return 0;
}
/**
 * @details Devolve o halt mais severo entre dois halts.
 * @return O halt de maior posto entre a e b.
 */
Halt worse_halt(Halt a, Halt b) { return halt_rank(b) > halt_rank(a) ? b : a; }
/**
 * @details Converte um NumericStatus em halt interno da integração.
 * @return Halt correspondente, com status de recurso mapeado para Budget.
 */
Halt status_to_halt(NumericStatus status) {
  switch (status) {
    case NumericStatus::Diverged: return Halt::Diverged;
    case NumericStatus::NonIntegrableSingularity: return Halt::Singularity;
    case NumericStatus::RecursionLimit: return Halt::Depth;

    case NumericStatus::Converged:

    case NumericStatus::GoalNotReached:

    case NumericStatus::EvaluationLimit:

    case NumericStatus::StepTooSmall:

    case NumericStatus::NotConverged:
    default: return Halt::Budget;   // EvaluationLimit/GoalNotReached/NotConverged: subclasse de recurso
  }
}

/**
 * @details Verifica se a expressão referencia a variável dada recursivamente.
 * @return true quando var aparece em qualquer subárvore.
 */
bool expr_refs_var(const Expression& expression, const Expression& var) {
  if (expression.is_null() || var.is_null()) return false;
  if (expr_equal(expression, var)) return true;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    if (expr_refs_var(ast_arg_at(expression, i), var)) return true;
  return false;
}

// Uma borda classificada ANTES da corrida:
//   constant  — valor independente de coordenadas (racional exato ou pi/e digitalizado com witness);
//   dependent — expressão sobre variáveis EXTERIORES já vinculadas, avaliada exatamente em Q.
struct BoundSlot {
  bool constant = false;
  Rational value;                 // classe constant
  double shift = 0.0;             // testemunha de digitalização (0 no caminho exato)
  Expression dependent;           // classe dependent: árvore avaliada em tempo de execução
};

struct PreparedRange {
  BoundSlot lo;
  BoundSlot hi;
};

// Classificação de UMA faixa. O veredito é enum explícito porque as causas apontam ações distintas:
//   BindingImpossible — referencia a própria variável ou uma interna (input INVÁLIDO, espelho da
//                        validação simbólica IterRangeInverted/DuplicateRangeVariable);
//   ShapeGap          — classe suportada inexistente (borda composta pi·x, Fn em borda…): ausência
//                        de capacidade, não entrada inválida.
enum class PrepVerdict { Ok, BindingImpossible, ShapeGap };

/**
 * @details Verifica se a borda dependente está na forma aritmética racional composicional.
 * @return true para Symbol, Rational, Add, Mul e Pow de base racional.
 */
bool bound_is_rational_shape(const Expression& edge) {
  if (is_any_of(edge.type(), AtomicNodeType::Symbol, NumericNodeType::Rational)) return true;
  if (is_kind(edge.type(), AlgebraicNodeType::Add)) {
    if (ast_arg_count(edge) == 0) return false;
    for (std::size_t i = 0; i < ast_arg_count(edge); ++i)
      if (!bound_is_rational_shape(ast_arg_at(edge, i))) return false;
    return true;
  }
  if (is_kind(edge.type(), AlgebraicNodeType::Mul)) return true;
  if (is_kind(edge.type(), AlgebraicNodeType::Pow)) {
    return ast_arg_count(edge) == 2 && bound_is_rational_shape(ast_arg_at(edge, 0));
  }
  return false;  // demais formas (inclui novos nós)
}

// Veredito de prepare_range: range é válido somente quando verdict é Ok (ok()); nos demais
// casos (BindingImpossible/ShapeGap) range permanece no padrão e não deve ser usado.
struct RangePrep {
  PrepVerdict verdict = PrepVerdict::ShapeGap;  // fail-closed: sem preparar, não é Ok
  PreparedRange range;
  bool ok() const { return verdict == PrepVerdict::Ok; }
};

/**
 * @details Classifica uma faixa iterada como constante ou dependente.
 * @param depth profundidade da dimensão na iteração.
 * @param digits dígitos de digitalização.
 * @return RangePrep com verdict Ok e range preenchido, ou BindingImpossible/ShapeGap.
 */
RangePrep prepare_range(const IteratedRange& range, const std::vector<IteratedRange>& ranges,
                        std::size_t depth, long long digits) {
  // Binding impossível PRIMEIRO (antes até da digitalização): ordem/escopo inválido é input ruim.
  for (std::size_t j = depth; j < ranges.size(); ++j) {
    if (expr_refs_var(range.lower, ranges[j].variable) ||
        expr_refs_var(range.upper, ranges[j].variable))
      return RangePrep{PrepVerdict::BindingImpossible, PreparedRange{}};
  }
  // Classificação POR BORDA: constante pura (racional ou pi/e digitalizado com witness) vence; a
  // verificação de forma racional-composicional vale SOMENTE para a classe dependent — bordas já
  // digitalizadas não passam por ela (medido: pi em borda caía em ShapeGap indevido).
  auto classify_edge = [&](const Expression& edge) -> std::pair<PrepVerdict, BoundSlot> {
    if (const auto value = digitize_approximate_bound(edge, digits))
      return {PrepVerdict::Ok, BoundSlot{true, value->value, value->shift, Expression()}};
    if (!bound_is_rational_shape(edge)) return {PrepVerdict::ShapeGap, BoundSlot{}};
    return {PrepVerdict::Ok, BoundSlot{false, Rational(), 0.0, edge}};
  };
  const auto [lo_verdict, lo_slot] = classify_edge(range.lower);
  if (lo_verdict != PrepVerdict::Ok) return RangePrep{lo_verdict, PreparedRange{}};
  const auto [hi_verdict, hi_slot] = classify_edge(range.upper);
  return RangePrep{hi_verdict, PreparedRange{lo_slot, hi_slot}};
}

/**
 * @details Avalia exatamente uma borda dependente nas coordenadas já vinculadas.
 * @return Valor racional exato, ou std::nullopt para símbolo fora das coordenadas ou forma fora da classe.
 */
std::optional<Rational> eval_dependent_bound(const Expression& bound,
                                             const std::vector<IteratedRange>& ranges,
                                             std::size_t depth,
                                             const std::vector<Rational>& coords) {
  if (bound.is_null()) return std::nullopt;
  
    
  if (is_kind(bound.type(), NumericNodeType::Rational)) {
      return bound.try_rational();
    
  }
  else if (is_kind(bound.type(), AtomicNodeType::Symbol)) {
      for (std::size_t i = 0; i < depth && i < coords.size(); ++i)
        if (expr_equal(bound, ranges[i].variable)) return coords[i];
      return std::nullopt;
    
  }
  else if (is_kind(bound.type(), AlgebraicNodeType::Add)) { {
      std::optional<Rational> acc;
      for (std::size_t i = 0; i < ast_arg_count(bound); ++i) {
        const auto value = eval_dependent_bound(ast_arg_at(bound, i), ranges, depth, coords);
        if (!value) return std::nullopt;
        acc = acc ? std::optional<Rational>(canon_rat_add(*acc, *value)) : value;
      }
      return acc;
    }
    
  }
  else if (is_kind(bound.type(), AlgebraicNodeType::Mul)) { {
      std::optional<Rational> acc(Rational(1));
      for (std::size_t i = 0; i < ast_arg_count(bound); ++i) {
        const auto value = eval_dependent_bound(ast_arg_at(bound, i), ranges, depth, coords);
        if (!value) return std::nullopt;
        acc = canon_rat_mul(*acc, *value);
      }
      return acc;
    }
    
  }
  else if (is_kind(bound.type(), AlgebraicNodeType::Pow)) { {
      if (ast_arg_count(bound) != 2) return std::nullopt;
      const auto base = eval_dependent_bound(ast_arg_at(bound, 0), ranges, depth, coords);
      const auto exponent = eval_dependent_bound(ast_arg_at(bound, 1), ranges, depth, coords);
      if (!base || !exponent || !exponent->is_integer()) return std::nullopt;
      if (!exponent->numerator().fits_long_long()) return std::nullopt;
      return num_detail::exact_power(*base, exponent->numerator().to_long_long());
    }

    
  }
  else {   // default: demais formas (inclui novos nós)
      return std::nullopt;
  }
}

// Estado compartilhado da corrida N-dimensional: coordenadas já vinculadas, contador GLOBAL de
// amostras, causa mais severa e cota acumulada dos níveis internos (sticky: falha interna propaga).
struct MultiState {
  const std::vector<IteratedRange>* ranges;
  const std::vector<PreparedRange>* prepared;
  const NIntegrateOptions* options;
  const Expression* integrand;       // face expressional (nula na caixa-preta)
  const BbProbe* black_box;          // face caixa-preta (nula na expressional)
  std::vector<Rational> coords;      // UMA coordenada por dimensão (preenchida progressivamente)
  long long spent = 0;               // orçamento global compartilhado entre TODAS as dimensões
  Halt halt = Halt::Ok;              // causa mais severa observada em qualquer nível
  double inner_err = 0.0;            // Σ cotas Estimated de TODOS os níveis (witness agregado)
  bool digitized = false;            // alguma borda Constant foi digitalizada (pi/e)
  bool shape_gap = false;            // geometria/classe fora da fatia: ausência estruturada {}
};

/**
 * @details Amostra o integrando ou a caixa-preta no ponto completo da dimensão mais interna.
 * @return Valor amostrado em double, ou std::nullopt quando não amostrável.
 */
std::optional<double> sample_point(const MultiState& state) {
  const Rational& x = state.coords.back();
  if (state.integrand) {
    std::vector<std::pair<Expression, Rational>> bindings;
    bindings.reserve(state.coords.size() - 1);
    for (std::size_t i = 0; i + 1 < state.coords.size(); ++i)
      bindings.emplace_back((*state.ranges)[i].variable, state.coords[i]);
    return num_detail::sample_double_with(*state.integrand, state.ranges->back().variable, x,
                                          bindings);
  }
  std::vector<Numeric> point;
  point.reserve(state.coords.size());
  for (const Rational& coord : state.coords) {
    const auto as_double = num_detail::rational_to_double(coord);
    if (!as_double) return std::nullopt;
    point.push_back(Numeric{*as_double});
  }
  return (*state.black_box->fn)(point).value();
}

struct LevelArg {
  MultiState* state;
  std::size_t depth;
};

std::optional<double> run_dimension(MultiState& state, std::size_t depth);

/**
 * @details Vincula a coordenada de um nível e desce para a próxima dimensão ou amostra.
 * @return Valor do nível, ou std::nullopt quando a dimensão interna não converge.
 */
std::optional<double> level_sample(const void* arg, const Rational& v) {
  const auto* level = static_cast<const LevelArg*>(arg);
  level->state->coords[level->depth] = v;
  if (level->depth + 1 == level->state->ranges->size()) return sample_point(*level->state);
  return run_dimension(*level->state, level->depth + 1);
}

/**
 * @details Resolve um slot de borda para valor racional e testemunha de digitalização.
 * @return Par valor e testemunha, ou std::nullopt quando fora da classe.
 */
std::optional<std::pair<Rational, double>> resolve_slot(const BoundSlot& slot,
                                    const std::vector<IteratedRange>& ranges,
                                    std::size_t depth, const std::vector<Rational>& coords) {
  if (slot.constant) return std::make_pair(slot.value, slot.shift);
  const auto value = eval_dependent_bound(slot.dependent, ranges, depth, coords);
  if (!value) return std::nullopt;
  return std::make_pair(*value, 0.0);   // avaliação EXATA em Q: testemunha zero
}

/**
 * @details Executa a quadratura 1D de uma dimensão sobre as faixas já vinculadas.
 * @return Valor estimado para o painel externo, ou std::nullopt com halt ou shape_gap registrado no estado.
 */
std::optional<double> run_dimension(MultiState& state, std::size_t depth) {
  const std::vector<IteratedRange>& ranges = *state.ranges;
  const PreparedRange& prep = (*state.prepared)[depth];
  const auto lo_slot = resolve_slot(prep.lo, ranges, depth, state.coords);
  const auto hi_slot = resolve_slot(prep.hi, ranges, depth, state.coords);
  if (!lo_slot || !hi_slot) { state.shape_gap = true; return std::nullopt; }
  if (!(lo_slot->first < hi_slot->first)) {
    // lower == upper: contribuição EXATA zero, sem amostrar; lower > upper é geometria invertida
    // fora da fatia (declaração honesta, não orientação assinada como no caminho simbólico).
    if (lo_slot->first == hi_slot->first) return 0.0;
    state.shape_gap = true;
    return std::nullopt;
  }
  // REVIEW(defect)[LIKELY]: run_dimension computes `remaining` but only checks <= 0 and then calls integrate_kernel with the full max_evaluations as its kernel budget; expected the remaining budget to be passed down, so one inner integration cannot overshoot the global budget by up to a whole inner budget.
  const long long remaining = state.options->limits.max_evaluations - state.spent;
  if (remaining <= 0) { state.halt = worse_halt(state.halt, Halt::Budget); return std::nullopt; }
  const LevelArg arg{&state, depth};
  // SHC-176 NÃO se aplica aqui (recusa medida, docs/lib_generic_review.md): numa fatia
  // interna o integrando pode ser legitimamente idêntico a zero (ex.: x·sin(y) em x=0) sem
  // subflow — o guard de massa só é válido quando a trajetória é a função inteira (1D).
  NIntegrationResult inner =
      integrate_kernel(Sampler{&level_sample, &arg}, lo_slot->first, hi_slot->first,
                       *state.options, /*expr_face=*/false, lo_slot->second, hi_slot->second);
  state.spent += inner.evaluations;
  if (prep.lo.shift != 0.0 || prep.hi.shift != 0.0) state.digitized = true;
  if (inner.status == NumericStatus::Converged && inner.value.trustworthy()) {
    const auto value_d = num_detail::rational_to_double(inner.value.value);
    const auto error_d = num_detail::rational_to_double(inner.value.error);
    if (!value_d) { state.halt = worse_halt(state.halt, Halt::Budget); return std::nullopt; }
    state.inner_err += error_d.value_or(0.0);   // cota deste nível entra no witness agregado
    return *value_d;
  }
  /* CAUSA PRECISA TEM PRIORIDADE: quando um nível interno abortou primeiro, o estado já carrega a
   * causa real (ex.: Budget do orçamento global); o kernel externo pode ter encostado em falha de
   * amostra NO ponto abortado e classificado Diverged/Singularity por posição (mark_failure não
   * sabe POR QUE o callback devolveu nulo). Medido: budget-esgotado no nível y saía como Diverged
   * — alegação matemática FALSA. Sticky: merge só quando ninguém falou antes. */
  if (state.halt == Halt::Ok)
    state.halt = worse_halt(state.halt, status_to_halt(inner.status));
  return std::nullopt;
}

/**
 * @details Integra em várias dimensões por quadratura adaptativa aninhada.
 * @param black_box função caixa-preta opcional; nullptr na face expressional.
 * @return NIntegrationResult com valor Estimated agregado quando converge, ou ausência estruturada.
 * @note Orçamento max_evaluations é global entre dimensões; máximo de 8 dimensões.
 */
NIntegrationResult n_integrate_ndim(const Expression& integrand,
                                    const std::function<Numeric(const std::vector<Numeric>&)>* black_box,
                                    const std::vector<IteratedRange>& ranges,
                                    const NIntegrateOptions& options) {
  NIntegrationResult none;   // ausência padrão da família: NotConverged + NotSupported
  if (ranges.size() < 2 || ranges.size() > MAX_ITERATED_DIMS) return none;
  if (!options.breakpoints.empty()) return none;   // particionamento ainda não implementado (vigente)
  // Entradas INVÁLIDAS primeiro (canal InvalidArgument, dados — sem literal novo, política strings):
  // variável duplicada é binding impossível; espelho da recusa simbólica DuplicateRangeVariable.
  for (std::size_t k = 0; k < ranges.size(); ++k)
    for (std::size_t j = k + 1; j < ranges.size(); ++j)
      if (expr_equal(ranges[k].variable, ranges[j].variable)) {
        NIntegrationResult invalid;
        invalid.failure = FailureKind::InvalidArgument;
        return invalid;
      }
  // Caminho-exato aditivo (espelho do 1D): integrando LITERALMENTE-zero converge a 0 sem amostrar.
  const auto exact_zero = integrand.try_rational();
  if (exact_zero && exact_zero->is_zero()) {
    NIntegrationResult result;
    result.status = NumericStatus::Converged;
    result.value = assemble_value(0.0, 0.0, num_detail::effective_digits(options));
    result.failure = FailureKind::None;
    return result;
  }
  std::vector<PreparedRange> prepared;
  prepared.reserve(ranges.size());
  for (std::size_t k = 0; k < ranges.size(); ++k) {
    const RangePrep prep = prepare_range(ranges[k], ranges, k, num_detail::effective_digits(options));
    if (prep.verdict == PrepVerdict::BindingImpossible) {
      NIntegrationResult invalid;
      invalid.failure = FailureKind::InvalidArgument;
      return invalid;
    }
    if (!prep.ok()) return none;   // ShapeGap: ausência de capacidade declarada
    prepared.push_back(prep.range);
  }
  const BbProbe bb_probe_ctx{black_box};
  MultiState state;
  state.ranges = &ranges;
  state.prepared = &prepared;
  state.options = &options;
  state.integrand = black_box ? nullptr : &integrand;
  state.black_box = black_box ? &bb_probe_ctx : nullptr;
  state.coords.assign(ranges.size(), Rational());
  const std::optional<double> acc = run_dimension(state, 0);
  if (state.shape_gap && !acc) return none;   // geometria/classe fora da fatia: ausência {}
  NIntegrationResult result;
  if (acc) {
    // Cota Estimada agregada: Σ cotas de TODOS os níveis (inclui testemunhas de digitalização e a
    // unidade decimal de cada nível) — monótona conservadora, nunca otimista.
    result.value = assemble_value(*acc, state.inner_err, num_detail::effective_digits(options));
    if (result.value.trustworthy()) {
      result.status = NumericStatus::Converged;
      result.failure = FailureKind::None;
    } else {
      // assemble_value falho (magnitude fora da ilha): ausência, nunca Converged+zero.
      result.status = NumericStatus::GoalNotReached;
      result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
      result.failure = FailureKind::ResourceLimit;
    }
  } else {
    result = classify(state.halt, options);
  }
  if (state.digitized)
    result.warnings.push_back(NumericWarning::BoundaryDigitized);
  result.evaluations = state.spent;
  return result;
}

}  // namespace

namespace {

// [R6b] Contour integral of a RATIONAL integrand by the residue theorem, exact in Q(i).
// Slice (declared, fail-closed outside): integrand parses as P(z)/Q(z) with P,Q polynomials
// over Q(i) (degree <= 16, Gaussian-literal coefficients); waypoints are Q(i) literals forming
// a closed simple polygon (>= 3 vertices, first == last). The denominator must factor
// completely over Q(i) (Gaussian-integer rational-root theorem + deflation); a residual
// factor with no Gaussian-rational root, a pole on the contour, or any other shape returns
// the empty ComplexApproximation (absence, never a guessed value). Residues use the Taylor
// shift at the pole, exact in Q(i). The value 2*pi*i*sign*sum(res) is irrational (pi), so it
// is published as Estimated via rational_of_double (same convention as n_integrate), except
// when the residue sum is 0 (exact Rigorous zero).
using ContourGauss = detail::Gauss;
using detail::gauss_add;
using detail::gauss_mul;
using detail::gauss_sub;

bool gauss_is_zero_val(const ContourGauss& g) { return g.re.is_zero() && g.im.is_zero(); }
std::vector<ContourGauss> poly_trim(std::vector<ContourGauss> p) {
  while (!p.empty() && gauss_is_zero_val(p.back())) p.pop_back();
  return p;
}
std::vector<ContourGauss> poly_add_c(const std::vector<ContourGauss>& a, const std::vector<ContourGauss>& b) {
  std::vector<ContourGauss> r(std::max(a.size(), b.size()), ContourGauss{});
  for (std::size_t i = 0; i < a.size(); ++i) r[i] = gauss_add(r[i], a[i]);
  for (std::size_t i = 0; i < b.size(); ++i) r[i] = gauss_add(r[i], b[i]);
  return poly_trim(r);
}
std::vector<ContourGauss> poly_mul_c(const std::vector<ContourGauss>& a, const std::vector<ContourGauss>& b) {
  if (a.empty() || b.empty()) return {};
  std::vector<ContourGauss> r(a.size() + b.size() - 1, ContourGauss{});
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j) r[i + j] = gauss_add(r[i + j], gauss_mul(a[i], b[j]));
  return poly_trim(r);
}
std::optional<std::vector<ContourGauss>> poly_pow_c(const std::vector<ContourGauss>& base, unsigned long long k) {
  if (base.empty()) { if (k == 0) return std::vector<ContourGauss>{ContourGauss{Rational{1}, Rational{}}}; return std::nullopt; }
  std::vector<ContourGauss> result{ContourGauss{Rational{1}, Rational{}}};
  std::vector<ContourGauss> cur = base;
  while (k) {
    if (k & 1ULL) result = poly_mul_c(result, cur);
    k >>= 1ULL;
    if (k) { cur = poly_mul_c(cur, cur); if (cur.size() > 17) return std::nullopt; }
  }
  return result;
}
std::optional<ContourGauss> poly_eval(const std::vector<ContourGauss>& p, const ContourGauss& z) {
  ContourGauss acc{};
  for (std::size_t i = p.size(); i-- > 0;) { acc = gauss_mul(acc, z); acc = gauss_add(acc, p[i]); }
  return acc;
}
struct RatFunc { std::vector<ContourGauss> num, den; };
std::optional<RatFunc> parse_rat_func(const Expression& e, const Expression& var, int depth) {
  if (depth > 24) return std::nullopt;
  if (const auto lit = num_detail::eval_gauss(e))
    return RatFunc{std::vector<ContourGauss>{ContourGauss{lit->real_part(), lit->imaginary_part()}},
                   {ContourGauss{Rational{1}, Rational{}}}};
  if (e.type() == identity_of(AtomicNodeType::Symbol) && expr_equal(e, var))
    return RatFunc{{ContourGauss{}, ContourGauss{Rational{1}, Rational{}}}, {ContourGauss{Rational{1}, Rational{}}}};
  if (e.type() == identity_of(AlgebraicNodeType::Add)) {
    std::optional<RatFunc> acc;
    for (std::size_t i = 0; i < ast_arg_count(e); ++i) {
      auto term = parse_rat_func(ast_arg_at(e, i), var, depth + 1);
      if (!term) return std::nullopt;
      if (!acc) acc = term;
      else {
        auto num = poly_add_c(poly_mul_c(acc->num, term->den), poly_mul_c(term->num, acc->den));
        auto den = poly_mul_c(acc->den, term->den);
        if (num.size() > 17 || den.size() > 17) return std::nullopt;
        acc = RatFunc{num, den};
      }
    }
    return acc;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    RatFunc acc{{ContourGauss{Rational{1}, Rational{}}}, {ContourGauss{Rational{1}, Rational{}}}};
    for (std::size_t i = 0; i < ast_arg_count(e); ++i) {
      auto factor = parse_rat_func(ast_arg_at(e, i), var, depth + 1);
      if (!factor) return std::nullopt;
      acc.num = poly_mul_c(acc.num, factor->num);
      acc.den = poly_mul_c(acc.den, factor->den);
      if (acc.num.size() > 17 || acc.den.size() > 17) return std::nullopt;
    }
    return acc;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2) {
    const auto exp = ast_arg_at(e, 1).try_rational();
    if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long()) return std::nullopt;
    const long long k = exp->numerator().to_long_long();
    if (k < -16 || k > 16) return std::nullopt;
    auto base = parse_rat_func(ast_arg_at(e, 0), var, depth + 1);
    if (!base || base->num.empty()) return std::nullopt;
    if (k >= 0) {
      auto n = poly_pow_c(base->num, static_cast<unsigned long long>(k));
      auto d = poly_pow_c(base->den, static_cast<unsigned long long>(k));
      if (!n || !d) return std::nullopt;
      return RatFunc{*n, *d};
    }
    auto n = poly_pow_c(base->den, static_cast<unsigned long long>(-k));
    auto d = poly_pow_c(base->num, static_cast<unsigned long long>(-k));
    if (!n || !d) return std::nullopt;
    return RatFunc{*n, *d};
  }
  return std::nullopt;
}
// Taylor shift: coefficients of P(a + t), ascending in t (binomial, exact in Q(i)).
std::vector<ContourGauss> poly_shift(const std::vector<ContourGauss>& p, const ContourGauss& a) {
  std::vector<ContourGauss> result(p.size());
  for (std::size_t k = 0; k < p.size(); ++k) {
    Integer binom{1};
    for (std::size_t j = 0; j <= k; ++j) {
      if (j > 0) binom = binom * Integer{static_cast<long long>(k - j + 1)} / Integer{static_cast<long long>(j)};
      const auto power = detail::gauss_pow(a, static_cast<unsigned long long>(k - j));
      if (!power) return {};
      ContourGauss term = gauss_mul(p[k], *power);
      const Rational scale{binom.to_long_long(), 1};
      term.re = canon_rat_mul(term.re, scale);
      term.im = canon_rat_mul(term.im, scale);
      result[j] = gauss_add(result[j], term);
    }
  }
  return poly_trim(result);
}
// Residue of P/Q at pole a, via series division of shifted polys.
std::optional<ContourGauss> residue_at(const std::vector<ContourGauss>& num, const std::vector<ContourGauss>& den,
                                       const ContourGauss& a) {
  const auto num_shift = poly_shift(num, a);
  const auto den_shift = poly_shift(den, a);
  if (num_shift.empty() || den_shift.empty()) return std::nullopt;
  std::size_t m = 0;
  while (m < den_shift.size() && gauss_is_zero_val(den_shift[m])) ++m;
  if (m == 0 || m >= den_shift.size()) return std::nullopt;
  std::vector<ContourGauss> h(den_shift.begin() + static_cast<std::ptrdiff_t>(m), den_shift.end());
  if (h.empty() || gauss_is_zero_val(h.front())) return std::nullopt;
  std::vector<ContourGauss> series(m, ContourGauss{});
  for (std::size_t n = 0; n < m; ++n) {
    ContourGauss acc = n < num_shift.size() ? num_shift[n] : ContourGauss{};
    for (std::size_t i = 1; i <= n && i < h.size(); ++i) acc = gauss_sub(acc, gauss_mul(h[i], series[n - i]));
    auto q = detail::gauss_div(acc, h.front());
    if (!q) return std::nullopt;
    series[n] = *q;
  }
  return series[m - 1];
}
struct GaussInt { long long re = 0, im = 0; };
std::optional<GaussInt> gauss_int_divides(const GaussInt& d, const GaussInt& c) {
  const long long norm = d.re * d.re + d.im * d.im;
  if (norm == 0) return std::nullopt;
  const long long num_re = c.re * d.re + c.im * d.im;
  const long long num_im = c.im * d.re - c.re * d.im;
  if (num_re % norm != 0 || num_im % norm != 0) return std::nullopt;
  return GaussInt{num_re / norm, num_im / norm};
}
std::vector<GaussInt> gauss_int_divisors(const GaussInt& c) {
  const long long norm_c = c.re * c.re + c.im * c.im;
  std::vector<GaussInt> out;
  if (norm_c == 0 || norm_c > 10000) return out;   // cap: enumeration stays <= ~4e4 candidates
  for (long long x = -100; x <= 100; ++x) for (long long y = -100; y <= 100; ++y) {
    if (x == 0 && y == 0) continue;
    const long long n = x * x + y * y;
    if (n > 10000 || norm_c % n != 0) continue;
    if (gauss_int_divides(GaussInt{x, y}, c)) out.push_back(GaussInt{x, y});
  }
  return out;
}
std::optional<std::vector<GaussInt>> integer_form(const std::vector<ContourGauss>& p) {
  std::vector<Integer> dens;
  for (const auto& c : p) { dens.push_back(c.re.denominator()); dens.push_back(c.im.denominator()); }
  const Integer scale = detail::integer_lcm(dens);
  if (!scale.fits_long_long()) return std::nullopt;
  std::vector<GaussInt> out;
  for (const auto& c : p) {
    const Rational re_s = canon_rat_mul(c.re, Rational{scale.to_long_long(), 1});
    const Rational im_s = canon_rat_mul(c.im, Rational{scale.to_long_long(), 1});
    if (!re_s.is_integer() || !im_s.is_integer() || !re_s.numerator().fits_long_long() ||
        !im_s.numerator().fits_long_long()) return std::nullopt;
    out.push_back(GaussInt{re_s.numerator().to_long_long(), im_s.numerator().to_long_long()});
  }
  return out;
}
std::optional<ContourGauss> find_one_gauss_root(const std::vector<ContourGauss>& p) {
  if (p.size() < 2) return std::nullopt;
  auto ints = integer_form(p);
  if (!ints) return std::nullopt;
  while (!ints->empty() && (*ints)[ints->size() - 1].re == 0 && (*ints)[ints->size() - 1].im == 0) ints->pop_back();
  if (ints->size() < 2) return std::nullopt;
  if ((*ints).front().re == 0 && (*ints).front().im == 0) return ContourGauss{};
  const auto p_divs = gauss_int_divisors((*ints).front());
  const auto q_divs = gauss_int_divisors((*ints).back());
  if (p_divs.empty() || q_divs.empty()) return std::nullopt;
  for (const auto& pn : p_divs) for (const auto& qd : q_divs) {
    const auto cand = detail::gauss_div(ContourGauss{Rational{pn.re, 1}, Rational{pn.im, 1}},
                                        ContourGauss{Rational{qd.re, 1}, Rational{qd.im, 1}});
    if (!cand) continue;
    const auto ev = poly_eval(p, *cand);
    if (ev && gauss_is_zero_val(*ev)) return cand;
  }
  return std::nullopt;
}
std::optional<std::vector<ContourGauss>> deflate_by(const std::vector<ContourGauss>& p, const ContourGauss& a) {
  if (p.size() < 2) return std::nullopt;
  std::vector<ContourGauss> q(p.size() - 1);
  q.back() = p.back();
  for (std::size_t k = p.size() - 1; k-- > 1;) q[k - 1] = gauss_add(p[k], gauss_mul(a, q[k]));
  if (!gauss_is_zero_val(gauss_add(p.front(), gauss_mul(a, q.front())))) return std::nullopt;
  return poly_trim(q);
}
std::optional<std::vector<std::pair<ContourGauss, std::size_t>>> factor_denominator(
    const std::vector<ContourGauss>& den) {
  std::vector<std::pair<ContourGauss, std::size_t>> poles;
  auto current = den;
  while (current.size() > 1) {
    auto root = find_one_gauss_root(current);
    if (!root) return std::nullopt;
    auto quotient = deflate_by(current, *root);
    if (!quotient) return std::nullopt;
    bool found = false;
    for (auto& entry : poles) if (entry.first.re == root->re && entry.first.im == root->im) { ++entry.second; found = true; }
    if (!found) poles.emplace_back(*root, 1);
    current = *quotient;
  }
  return poles;
}
Rational cross2(const ContourGauss& a, const ContourGauss& b) {
  return canon_rat_sub(canon_rat_mul(a.re, b.im), canon_rat_mul(a.im, b.re));
}
bool pole_on_boundary(const ContourGauss& a, const std::vector<ContourGauss>& verts) {
  for (std::size_t i = 0; i + 1 < verts.size(); ++i) {
    const auto edge = ContourGauss{canon_rat_sub(verts[i + 1].re, verts[i].re), canon_rat_sub(verts[i + 1].im, verts[i].im)};
    const auto to_a = ContourGauss{canon_rat_sub(a.re, verts[i].re), canon_rat_sub(a.im, verts[i].im)};
    if (!cross2(edge, to_a).is_zero()) continue;
    if (std::min(verts[i].re, verts[i + 1].re) <= a.re && a.re <= std::max(verts[i].re, verts[i + 1].re) &&
        std::min(verts[i].im, verts[i + 1].im) <= a.im && a.im <= std::max(verts[i].im, verts[i + 1].im)) return true;
  }
  return false;
}
// Número de enrolamento de `verts` (polígono fechado, último vértice == primeiro)
// em torno de `a`: soma dos ângulos orientados subtendidos por cada aresta a
// partir de `a`, dividida por 2π. Não é paridade: uma travessia repetida dá
// enrolamento 2 (não 0), e lobos de um oito têm enrolamentos de sinais
// opostos. Devolve nullopt quando uma coordenada sai da ilha double ou a
// soma não é um múltiplo de 2π dentro de tolerância (ausência, nunca palpite).
std::optional<long long> winding_number(const ContourGauss& a,
                                        const std::vector<ContourGauss>& verts) {
  double total_angle = 0.0;
  for (std::size_t i = 0; i + 1 < verts.size(); ++i) {
    const auto u_re = num_detail::rational_to_double(canon_rat_sub(verts[i].re, a.re));
    const auto u_im = num_detail::rational_to_double(canon_rat_sub(verts[i].im, a.im));
    const auto v_re = num_detail::rational_to_double(canon_rat_sub(verts[i + 1].re, a.re));
    const auto v_im = num_detail::rational_to_double(canon_rat_sub(verts[i + 1].im, a.im));
    if (!u_re || !u_im || !v_re || !v_im) return std::nullopt;
    const double cross = *u_re * *v_im - *u_im * *v_re;
    const double dot = *u_re * *v_re + *u_im * *v_im;
    if (cross == 0.0 && dot == 0.0) return std::nullopt;   // vértice sobre o polo
    total_angle += std::atan2(cross, dot);
  }
  const double turns = total_angle / (2.0 * std::acos(-1.0));
  const long long winding = std::llround(turns);
  if (std::fabs(turns - static_cast<double>(winding)) > 1e-6) return std::nullopt;
  return winding;
}
}  // namespace

ComplexApproximation n_integrate_contour(const Expression& integrand, const Expression& variable,
                                        const std::vector<Expression>& waypoints,
                                        const NIntegrateOptions& options) {
  if (integrand.is_null() || variable.is_null() || waypoints.size() < 4) return ComplexApproximation{};
  std::vector<ContourGauss> verts;
  for (const Expression& wp : waypoints) {
    const auto lit = num_detail::eval_gauss(wp);
    if (!lit) return ComplexApproximation{};
    verts.push_back(ContourGauss{lit->real_part(), lit->imaginary_part()});
  }
  if (!(verts.front().re == verts.back().re && verts.front().im == verts.back().im)) return ComplexApproximation{};
  std::size_t distinct = 0;
  for (std::size_t i = 1; i < verts.size(); ++i)
    if (!(verts[i].re == verts[0].re && verts[i].im == verts[0].im)) ++distinct;
  if (distinct < 3) return ComplexApproximation{};
  Rational area2{};
  for (std::size_t i = 0; i + 1 < verts.size(); ++i) area2 = canon_rat_add(area2, cross2(verts[i], verts[i + 1]));
  if (area2.is_zero()) return ComplexApproximation{};
  auto rf = parse_rat_func(integrand, variable, 0);
  if (!rf || rf->den.empty() || rf->num.empty()) return ComplexApproximation{};
  auto poles = factor_denominator(rf->den);
  if (!poles) return ComplexApproximation{};
  ContourGauss total{};
  for (const auto& entry : *poles) {
    if (pole_on_boundary(entry.first, verts)) return ComplexApproximation{};
    const auto winding = winding_number(entry.first, verts);
    if (!winding) return ComplexApproximation{};
    if (*winding == 0) continue;
    const auto residue = residue_at(rf->num, rf->den, entry.first);
    if (!residue) return ComplexApproximation{};
    const ContourGauss scaled{Rational{*winding, 1}, Rational{0, 1}};   // enrolamento real
    total = gauss_add(total, gauss_mul(*residue, scaled));
  }
  if (gauss_is_zero_val(total))
    return ComplexApproximation{Approximation{Rational{}, Rational{}, BoundKind::Rigorous},
                                Approximation{Rational{}, Rational{}, BoundKind::Rigorous}};
  const double pi = std::acos(-1.0);
  const auto re_d = num_detail::rational_to_double(total.im);
  const auto im_d = num_detail::rational_to_double(total.re);
  if (!re_d || !im_d) return ComplexApproximation{};
  const long long digits = num_detail::effective_digits(options);
  const double re_acc = -2.0 * pi * *re_d;
  const double im_acc = 2.0 * pi * *im_d;
  auto re = assemble_value(re_acc, 1e-12 * std::max(1.0, std::fabs(re_acc)), digits);
  auto im = assemble_value(im_acc, 1e-12 * std::max(1.0, std::fabs(im_acc)), digits);
  if (!re.trustworthy() || !im.trustworthy()) return ComplexApproximation{};
  return ComplexApproximation{re, im};
}

}  // namespace symmath