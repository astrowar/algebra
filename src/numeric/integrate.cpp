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
#include "internal/rat_detail.hpp"
#include "symmath/core/machine_precision.hpp"   // tetos/tolerâncias derivam da config única

#include <cmath>
#include <functional>
#include <limits>
#include <utility>

#include "num_detail.hpp"
#include "symmath/numeric/transcendent.hpp"   // [SPRINT-0/DEF-1] transcendental_digits: canal de digitalização já existente
#include "internal/poly_canon.hpp"   // canon_rat_*: aritmética racional compartilhada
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

Rational decimal_unit(long long digits) {
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  return Rational(Integer(1), scale);
}

long long effective_digits(const NumericOptions& options) {
  long long digits = options.goals.accuracy_digits.value_or(options.working_digits);
  if (digits < 1) digits = 1;
  // Teto DERIVADO da config de precisão (binary64 → 15 histórico): pedir mais gera aviso, nunca silêncio.
  const long long working_cap = machine_working_digits();
  if (digits > working_cap) digits = working_cap;
  return digits;
}

bool precision_capped(const NumericOptions& options) {
  return options.goals.accuracy_digits.value_or(options.working_digits) > machine_working_digits();
}

// Largura REAL do intervalo [a, b] em double (larguras de painel entram nas fórmulas de Simpson).
double interval_width(const Rational& a, const Rational& b) {
  const auto width = num_detail::rational_to_double(canon_rat_add(b, canon_rat_neg(a)));
  return width.value_or(0.0);
}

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

// Onde falhar classifica: tocar a borda do domínio => divergência declarada; interior => singularidade.
// Na escada INT-10 a falha é de REPRESENTAÇÃO/amostragem em ponto já saneado => ausência de orçamento,
// nunca alegação de polo (o corte já removeu as bordas reais do domínio). Fora da ilha long long o
// mesmo vale (BUG-18): NaN de conversão não prova singularidade — é limite de representação.
void mark_failure(QuadKernel& kernel, const Rational& a, const Rational& b) {
  if (kernel.ladder || kernel.rep_exhausted) { kernel.halt = Halt::Budget; return; }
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

// Corte EXATO da escada: width / 4^level como racional (nenhuma perda na definição do corte).
Rational cut_at(const Rational& width, int level) {
  const Rational divisor(Integer(4).pow(static_cast<unsigned>(level)));
  return canon_rat_div(width, divisor).value_or(Rational());
}

// Sonda de assinatura em UMA borda ruim: peso eps·|f(borda±eps)| precisa DECAIR ao longo da escada.
// Polo real congela o peso => rejeição => Diverged; forma não amostrável perto da borda também.
bool probe_side(const Sampler& sample, const Rational& edge, const Rational& width, bool up,
                double width_d, long long& spent) {
  double at_two = 0.0, at_gate = 0.0;
  for (int step = 1; step <= PROBE_LEVELS; ++step) {
    const Rational shift = up ? cut_at(width, step) : canon_rat_neg(cut_at(width, step));
    auto value = sample(canon_rat_add(edge, shift));
    spent++;
    if (!value || !std::isfinite(*value)) return false;
    const double weight = std::fabs(*value) * (width_d / std::pow(4.0, step));
    if (step == 2) at_two = weight;
    if (step == PROBE_LEVELS) at_gate = weight;
  }
  return at_gate <= PROBEGATE_DECAY * at_two;
}

bool edge_signature_ok(const Sampler& sample, const Rational& lo, const Rational& hi,
                       const Rational& width, bool lo_bad, bool hi_bad, long long& spent) {
  const double width_d = interval_width(lo, hi);
  if (lo_bad && !probe_side(sample, lo, width, true, width_d, spent)) return false;
  if (hi_bad && !probe_side(sample, hi, width, false, width_d, spent)) return false;
  return true;
}

// Núcleo do Simpson adaptativo sobre [lo,hi]: kernel comum a todos os caminhos deste arquivo.
QuadKernel init_kernel(const Sampler& sample, const Rational& lo, const Rational& hi,
                       const NumericOptions& options) {
  QuadKernel kernel;
  kernel.sample = sample;
  kernel.tol_total = std::pow(10.0, -static_cast<double>(effective_digits(options)));
  kernel.total_width = interval_width(lo, hi);
  kernel.budget = options.limits.max_evaluations;
  kernel.max_depth = options.limits.max_recursion;
  kernel.domain_lo = lo;
  kernel.domain_hi = hi;
  kernel.trace = options.record_trace;
  return kernel;
}

struct LevelRun { Halt halt = Halt::Ok; double acc = 0.0; double err = 0.0; long long evals = 0; };

// Um degrau da escada: Simpson adaptativo entre os cortes (só amostras finitas alcançáveis).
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

// Escada de cortes até a certificação: incrementos entre níveis devem decair até a tolerância.
ScanVerdict scan_ladder(const Sampler& sample, const Rational& lo, const Rational& hi,
                        const NumericOptions& options, bool lo_bad, bool hi_bad, long long spent) {
  ScanVerdict verdict;
  const double user_tol = std::pow(10.0, -static_cast<double>(effective_digits(options)));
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

NIntegrationResult diverged_result(long long spent) {
  NIntegrationResult result;
  result.status = NumericStatus::Diverged;
  result.failure = FailureKind::InvalidArgument;
  result.evaluations = spent;
  return result;
}

// Caminho INT-10: borda não avaliável => sonda de assinatura + escada certificada. A classificação
// reaproveita classify() via um kernel-portador do veredito (mesma tabela de status/avisos).
NIntegrationResult edge_scan_result(Sampler sample, const Rational& lo, const Rational& hi,
                                    const NumericOptions& options, bool lo_bad, bool hi_bad) {
  long long spent = 0;
  const Rational width = canon_rat_add(hi, canon_rat_neg(lo));
  if (!edge_signature_ok(sample, lo, hi, width, lo_bad, hi_bad, spent)) return diverged_result(spent);
  const ScanVerdict verdict = scan_ladder(sample, lo, hi, options, lo_bad, hi_bad, spent);
  NIntegrationResult result;
  QuadKernel carrier;
  carrier.halt = verdict.halt;
  classify(result, carrier, options);
  if (verdict.halt == Halt::Ok) {
    result.value = assemble_value(verdict.acc, verdict.tail + verdict.inner_err, effective_digits(options));
    result.failure = FailureKind::None;
  }
  result.evaluations = verdict.evals;
  return result;
}

// SHC-176: `expr_face` distingue o caminho-expressional (o integrando É uma Expression: zeros
// amostrados SEM nó-funcional estrutural são suspeito-de-subflow — exp(-2500)==0.0 medido) do
// caixa-preta (a chamada externa pode SER legitimamente-identicamente-zero; o pin-existing da casa
// 'caixa-preta integraliza a constante zero' preserva Converged e o risco-residual-vacuidade fica
// DECLARADO-nota-ao-dono em vez de quebrar contrato-publicado existente).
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
    NIntegrationResult result;
    classify(result, kernel, options);
    return result;
  }
  refine(kernel, lo, hi, *fa, *fm, *fb, 0);
  NIntegrationResult result;
  classify(result, kernel, options);
  if (result.status == NumericStatus::Converged) {
    // SHC-176 GUARD-DE-MASSA: convergência por vacuidade — toda a trajetária amostrou EXATAMENTE
    // zero e há span-aceito-cego (medido c33: ∫₋₁₀¹⁰e^(−10000(x−½)²)dx publicava 0±1-unit com
    // verdade √(π/10000)≈0.0177 FORA-da-cota; defecto-motivador-citado-em-value.hpp:5-12). Sem UMA
    // amostra-nonzero não há evidência-positive-de-forma: 'Converged'+cota-apertada seria status>
    // provado. Downgrade-honesto-com-tipos-existing: ausência (valor não-assemblado; trustworthy()
    // ==false) + GoalNotReached + aviso ConvergenceNotVerified — nunca número errado publicado.
    // Limitação-registrada: pico-parcialmente-amostrado (≥1 nonzero na trajetória) segue no caminho
    // atual; breakpoints-do-usuário seguiriam como fecho mas são feature-nova-fora-deste-lote.
    if (expr_face && !kernel.saw_nonzero && kernel.zero_span > 0.0) {
      result.status = NumericStatus::GoalNotReached;
      result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
      result.failure = FailureKind::ResourceLimit;
    } else {
      result.value = assemble_value(kernel.acc, kernel.err_sum, effective_digits(options));
      result.failure = FailureKind::None;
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

std::optional<std::pair<Rational, double>> digitize_bound(const Expression& edge,
                                                         long long digits,
                                                         bool* transcendental) {
  const auto exact = edge.try_rational();
  if (exact) return std::make_pair(*exact, 0.0);   // caminho exato vigente: intocado
  *transcendental = true;
  const TranscendentDigits td = transcendental_digits(edge, digits);
  if (!td.available) return std::nullopt;          // composto (pi*e…) etc.: recusa nomeada própria
  const auto quantized = num_detail::rational_of_double(td.value, digits);
  if (!quantized) return std::nullopt;             // fora da ilha de representação: ausência honesta
  // δ conservador: resto da série + erro de representação (ambos medidos em Q EXATO pela infra)
  // + um inteiro da unidade decimal (llround do passo de quantização arredonda para cima).
  const double quantization = 1.0 / std::pow(10.0, static_cast<double>(digits));
  return std::make_pair(*quantized, td.achieved_error + quantization);
}

std::optional<DigitizedBounds> constant_bounds(const IteratedRange& range, long long digits) {
  bool transcendental = false;
  const auto lo = digitize_bound(range.lower, digits, &transcendental);
  const auto hi = digitize_bound(range.upper, digits, &transcendental);
  if (!lo || !hi || !(lo->first < hi->first)) return std::nullopt;
  return DigitizedBounds{lo->first, hi->first, lo->second, hi->second, transcendental};
}

}  // namespace

NIntegrationResult n_integrate(const Expression& integrand, const std::vector<IteratedRange>& ranges,
                              const NIntegrateOptions& options) {
  // Um range de bordas constantes; breakpoints enviados exigem particionamento ainda não implementado.
  if (ranges.size() != 1 || !options.breakpoints.empty()) return NIntegrationResult{};
  const auto bounds = constant_bounds(ranges.front(), effective_digits(options));
  if (!bounds) return NIntegrationResult{};
  // Caminho-exato aditivo (precedente-casa 'zero exato verificável por substituição direta'): o
  // integrando LITERALMENTE-zero converge a 0 sem amostragem — preserva a face legítima ∫0 contra
  // o guard-de-massa SHC-176, que degrada apenas quadraturas SEM evidência-positive-de-forma.
  const auto exact_zero = integrand.try_rational();
  if (exact_zero && exact_zero->is_zero()) {
    NIntegrationResult result;
    result.status = NumericStatus::Converged;
    result.value = assemble_value(0.0, 0.0, effective_digits(options));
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

namespace {
struct BbProbe {
  const std::function<Numeric(const std::vector<Numeric>&)>* fn;
};
std::optional<double> bb_probe(const void* ctx, const Rational& x) {
  const auto* p = static_cast<const BbProbe*>(ctx);
  const auto point = num_detail::rational_to_double(x);
  if (!point) return std::nullopt;
  return (*p->fn)({Numeric{*point}}).value();
}
}  // namespace

NIntegrationResult n_integrate_black_box(
    const std::function<Numeric(const std::vector<Numeric>&)>& sample_fn,
    const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options) {
  if (ranges.size() != 1 || !options.breakpoints.empty()) return NIntegrationResult{};
  const auto bounds = constant_bounds(ranges.front(), effective_digits(options));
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

ComplexApproximation n_integrate_contour(const Expression&, const Expression&,
                                        const std::vector<Expression>&, const NIntegrateOptions&) {
  // Contorno complexo exige avaliação complexa no núcleo (par real/imag sem prova de realidade,
  // D28): ausência declarada em vez de parte real fingida.
  return ComplexApproximation{};
}

}  // namespace symmath