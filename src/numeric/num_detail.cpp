// num_detail.cpp — implementação dos helpers privados do eixo numérico. Ver num_detail.hpp.
#include "num_detail.hpp"
#include "symmath/core/machine_precision.hpp"   // tetos derivam da config única

#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

#include "internal/ast_args.hpp"
#include "internal/free_symbols.hpp"  // free_symbols_of: binder-aware (Lambda/Sum/Integral/Series/Limit)
#include "internal/poly_canon.hpp"
#include "internal/fn_catalog.hpp"
#include "symmath/core/constants.hpp"   // [P1-a] is_constant_named(value, "I")

namespace symmath {
namespace num_detail {
// Declaracoes locais (uso so neste TU; removidas do header de detalhe).
std::optional<double> trigamma_real(double z);


namespace {

// Números de Bernoulli pares B2, B4, ..., B24 (m = 1..12; índice m-1).
// ÚNICA fonte (numeric.md §2): os consumidores Euler-Maclaurin / assintóticas de
// digama/poligama tomam prefixos por índice — uma correção aqui vale para todos.
constexpr double kBernoulliEven[12] = {1.0 / 6, -1.0 / 30, 1.0 / 42, -1.0 / 30, 5.0 / 66,
                                       -691.0 / 2730, 7.0 / 6, -3617.0 / 510, -43867.0 / 798,
                                       174611.0 / 330, 854513.0 / 138, -236364091.0 / 2730};
static_assert(sizeof(kBernoulliEven) / sizeof(kBernoulliEven[0]) == 12,
              "B2..B24: 12 números pares");

}  // namespace

/**
 * @details Calcula Si(x) por série de Taylor com recorrência de termos.
 * @return Valor de Si(x), ou std::nullopt quando não converge dentro do teto.
 */
std::optional<double> si_taylor(double arg) {
  // Si(x) = Σ (-1)^k x^{2k+1}/((2k+1)(2k+1)!): t_{k+1} = -t_k·x²·(2k+1)/((2k+2)(2k+3)²).
  // (A recorrência sem o fator (2k+1)/(2k+3) é a do SIN — bug medido: Si(1) saía 0.8414.)
  double term = arg;
  double result = term;
  for (int k = 0; k < 120; ++k) {
    const double kk = static_cast<double>(k);
    term = -term * (arg * arg) * (2.0 * kk + 1.0) / ((2.0 * kk + 2.0) * (2.0 * kk + 3.0) * (2.0 * kk + 3.0));
    result += term;
    if (std::fabs(term) < 1e-15 * (1.0 + std::fabs(result))) return result;
  }
  return std::nullopt;
}

/**
 * @details Calcula Ci(x) por série em 0 < x ≤ 10: Ci(x) = γ + ln x + Σ_{k≥1} (-1)^k x^{2k}/(2k·(2k)!).
 * @return Valor de Ci(x), ou std::nullopt fora de (0,10] ou sem convergência no teto.
 * @note Ci(0+) é singular (logarítmica) e x ≤ 0 fica fora (ramo real da série é em |x|;
 * a definição por integral para x<0 passa pela singularidade em 0). Teto de 10: além dele
 * a cancelação da série degrada a precisão e a ausência é honesta, como no erfi.
 */
std::optional<double> ci_series(double arg) {
  constexpr double kEulerGamma = 0.5772156649015328606;
  if (!std::isfinite(arg) || arg <= 0.0 || arg > 10.0) return std::nullopt;
  double term = -arg * arg / 4.0;   // k = 1: -x²/(2·2!)
  double result = kEulerGamma + std::log(arg) + term;
  for (int k = 1; k < 200; ++k) {
    // term_{k+1} = -term_k · x²·(2k) / ((2k+2)·(2k+1)·(2k+2))  [razão dos denominadores]
    term = -term * (arg * arg) * (2.0 * k) / ((2.0 * k + 2.0) * (2.0 * k + 1.0) * (2.0 * k + 2.0));
    result += term;
    if (std::fabs(term) < 1e-15 * (1.0 + std::fabs(result))) return result;
  }
  return std::nullopt;
}

/**
 * @details Calcula erfi(x) por série de Taylor com recorrência de termos, |x| <= 10.
 * @return Valor de erfi(x), ou std::nullopt fora de |x| <= 10, não finito ou sem
 *         convergência no teto de iterações.
 * @note erfi(x) = (2/√π)·Σ_{n>=0} x^{2n+1}/(n!(2n+1)). Para x real todos os
 *   termos têm o sinal de x (sem cancelação) e a série converge para todo x:
 *   não é preciso continuação analítica — o corte histórico em |x| <= 3 era
 *   escolha conservadora do implementador (teto de 60 iterações), sem pin de
 *   teste nem medida de precisão. A razão de termos
 *   r_n = t_{n+1}/t_n = x²(2n+1)/((n+1)(2n+3)) decresce com n, logo quando
 *   r_n < 1 a cauda a partir do próximo termo é majorada pela geométrica
 *   |t_{n+1}|/(1-r_n) (todas as razões seguintes são <= r_n). Parada: essa
 *   cota de cauda — sobre o resto ainda não somado, não sobre o último termo
 *   somado — fica < 1e-15·(1+|soma parcial|). Teto duro de 400 termos
 *   (medido: |x|=10 fecha em ~192). A recorrência anterior omitia o fator
 *   (2n+1) da razão e publicava valores errados já em |x| <= 3.
 */
std::optional<double> erfi_taylor(double arg) {
  if (!std::isfinite(arg) || std::fabs(arg) > 10.0) return std::nullopt;
  if (arg == 0.0) return 0.0;
  const double x2 = arg * arg;
  double term = arg;   // n = 0: x
  double sum = term;
  for (int n = 0; n < 400; ++n) {
    const double ratio = x2 * (2.0 * static_cast<double>(n) + 1.0) /
                         ((static_cast<double>(n) + 1.0) * (2.0 * static_cast<double>(n) + 3.0));
    const double next = term * ratio;
    if (ratio < 1.0 && std::fabs(next) / (1.0 - ratio) < 1e-15 * (1.0 + std::fabs(sum)))
      return 2.0 * sum / std::sqrt(std::acos(-1.0));
    term = next;
    sum += term;
    if (!std::isfinite(term) || !std::isfinite(sum)) return std::nullopt;
  }
  return std::nullopt;
}

/**
 * @details Calcula Ei(x) por série direta ou fração continuada de Lentz.
 * @return Valor de Ei(x), ou std::nullopt para x não finito, zero ou não convergente.
 */
std::optional<double> ei_series(double x) {
  if (!std::isfinite(x) || x == 0.0) return std::nullopt;
  constexpr double kEulerGamma = 0.5772156649015328606;
  if (x >= -12.0) {
    double term = x;   // k = 1: x/(1·1!)
    double sum = kEulerGamma + std::log(std::fabs(x)) + term;
    for (int k = 1; k < 400; ++k) {
      term *= x * static_cast<double>(k) / (static_cast<double>(k + 1) * static_cast<double>(k + 1));
      sum += term;
      if (std::fabs(term) < 1e-16 * (1.0 + std::fabs(sum))) return sum;
    }
    return std::nullopt;
  }
  const double z = -x;   // z > 12: E1(z) por Lentz
  constexpr double tiny = 1e-300;
  double f = 1.0;        // b0 = 1 (primeiro denominador é 1 + 1/(z+1 - ...))
  double c = 1.0;
  double d = 0.0;
  for (int k = 1; k <= 200; ++k) {
    const double ak = (k == 1) ? 1.0 : -static_cast<double>(k);
    const double bk = z + static_cast<double>(k);
    d = ak * d + bk;
    if (std::fabs(d) < tiny) d = tiny;
    c = bk + ak / c;
    if (std::fabs(c) < tiny) c = tiny;
    d = 1.0 / d;
    const double del = c * d;
    f *= del;
    if (std::fabs(del - 1.0) < 1e-16) break;
  }
  return std::optional<double>(-std::exp(-z) / z / f);
}

/**
 * @details Calcula zeta(s) por Euler–Maclaurin com cauda assintótica.
 * @return Valor de zeta(s), ou std::nullopt para s não finito ou s=1.
 */
std::optional<double> zeta_euler_maclaurin(double s) {
  if (!std::isfinite(s) || s == 1.0) return std::nullopt;
  constexpr int kN = 20;
  double sum = 0.0;
  for (int k = 1; k < kN; ++k) sum += std::pow(static_cast<double>(k), -s);
  /* Polo separado (decisão do dono): N^{1-s}/(s-1) = 1/h + expm1(-h·ln N)/h
   * com h = s-1. A parte regular usa expm1 — sem subtrair dois números
   * enormes perto de h=0; em h->0 o segundo termo tende a -ln N. */
  const double h = s - 1.0;
  sum += 1.0 / h + std::expm1(-h * std::log(static_cast<double>(kN))) / h +
         0.5 * std::pow(static_cast<double>(kN), -s);
  double rising = s;  // (s)_{2m-1}: m=1 -> s; cada passo multiplica por dois fatores
  for (int m = 1; m <= 8; ++m) {
    if (m > 1) rising *= (s + 2.0 * m - 3.0) * (s + 2.0 * m - 2.0);
    double factorial = 1.0;
    for (int i = 2; i <= 2 * m; ++i) factorial *= static_cast<double>(i);
    sum += kBernoulliEven[m - 1] * rising / factorial *
           std::pow(static_cast<double>(kN), -s - 2.0 * m + 1.0);
  }
  return std::isfinite(sum) ? std::optional<double>(sum) : std::nullopt;
}

// --- Helpers extraidos de fn_double (mesma logica, mesma prova de convergencia) ---

std::optional<double> lambert_w_principal(double arg) {
  // W principal (ramo W_0): Newton-Raphson em f(w) = w·e^w − x, f'(w) = e^w·(w+1).
  // Dominio real: x >= -1/e; abaixo disso nao ha ramo real (nullopt, nunca NaN).
  // Chute inicial robusto: x >= e -> log(x) - log(log(x)); caso contrario w = x.
  // Nao-convergencia em 100 iteracoes ou passo nao-finito -> nullopt.
  if (arg < -1.0 / std::exp(1.0)) return std::nullopt;
  if (arg == 0.0) return 0.0;
  double w = (arg >= std::exp(1.0)) ? std::log(arg) - std::log(std::log(arg)) : arg;
  bool converged = false;
  for (int iter = 0; iter < 100; ++iter) {
    const double ew = std::exp(w);
    const double df = ew * (w + 1.0);
    if (!std::isfinite(ew) || df == 0.0) return std::nullopt;
    const double w_new = w - (w * ew - arg) / df;
    if (!std::isfinite(w_new)) return std::nullopt;
    w = w_new;
    /* Criterio em w, nao em residual: erro ~ residual/|f'(w)|. Perto da
     * ramificacao f'(w)=e^w(w+1) -> 0 e residual pequeno NAO limita o erro
     * em w (o criterio antigo publicava w errado com confianca). */
    const double ew2 = std::exp(w);
    const double df2 = ew2 * (w + 1.0);
    if (std::isfinite(ew2) && df2 != 0.0 &&
        std::fabs(w * ew2 - arg) / std::fabs(df2) <= 1e-13 * std::max(1.0, std::fabs(w))) {
      converged = true;
      break;
    }
  }
  if (!converged) return std::nullopt;
  return w;
}

std::optional<double> lambert_w_minus1(double arg) {
  // W_-1 (segundo ramo real): Newton-Raphson em f(w) = w·e^w − x com a
  // salvaguarda w < -1 (iterada que cruza -1 volta para (w-1)/2). Dominio
  // real [-1/e, 0); fora dele nullopt (nunca NaN). Chute: log(-x), refinado
  // por log(-x) - log(-log(-x)) para x > -0.1.
  const double minus_inv_e = -1.0 / std::exp(1.0);
  if (arg < minus_inv_e || arg >= 0.0) return std::nullopt;
  if (arg == minus_inv_e) return -1.0;
  double w = std::log(-arg);
  if (arg > -0.1) w = std::log(-arg) - std::log(-std::log(-arg));
  bool converged = false;
  for (int iter = 0; iter < 100; ++iter) {
    const double ew = std::exp(w);
    const double df = ew * (w + 1.0);
    if (!std::isfinite(ew) || df == 0.0) return std::nullopt;
    double w_new = w - (w * ew - arg) / df;
    if (!std::isfinite(w_new)) return std::nullopt;
    if (w_new > -1.0) w_new = (w - 1.0) / 2.0;   // salvaguarda: ramo e (-inf, -1)
    w = w_new;
    /* Criterio em w, nao em residual: erro ~ residual/|f'(w)| (mesma
     * correcao do ramo principal — perto da ramificacao f' -> 0). */
    const double ew2 = std::exp(w);
    const double df2 = ew2 * (w + 1.0);
    if (std::isfinite(ew2) && df2 != 0.0 &&
        std::fabs(w * ew2 - arg) / std::fabs(df2) <= 1e-13 * std::max(1.0, std::fabs(w))) {
      converged = true;
      break;
    }
  }
  if (!converged) return std::nullopt;
  return w;
}

std::optional<double> zeta_value(double arg) {
  // Zeros triviais: zeta(-2m) = 0 exatamente (equacao funcional: seno se anula).
  if (arg < 0.0 && arg == std::floor(arg) && std::fmod(arg, 2.0) == 0.0) return 0.0;
  if (arg < 0.0) {
    // s<0 via REFLEXAO (DLMF 25.2.2): a EM e assintotica e cancela
    // catastróficamente para s<<0 (medido: zeta(-9) errava 2.3e-3 com bound
    // 7e-15; zeta(-31) dava 1.4e27 vs 4.7e8). A reflexao move para 1-s>1,
    // onde a EM e precisa. Gamma(1-s) estoura p/ s<-170 => ausencia honesta.
    const double t = 1.0 - arg;
    const auto zeta_t = zeta_euler_maclaurin(t);
    const double gamma_t = std::tgamma(t);
    if (!zeta_t || !std::isfinite(gamma_t)) return std::nullopt;
    const double reflected = std::pow(2.0, arg) * std::pow(std::numbers::pi_v<double>, arg - 1.0) *
                             std::sin(std::numbers::pi_v<double> * arg / 2.0) * gamma_t * *zeta_t;
    if (!std::isfinite(reflected)) return std::nullopt;
    return reflected;
  }
  const auto value = zeta_euler_maclaurin(arg);
  if (!value) return std::nullopt;
  return *value;
}

std::optional<double> harmonic_number_value(double arg) {
  // H(n) = soma_{k=1}^n 1/k para inteiro n em [0, 10^6] (soma direta);
  // fracionario x >= 0 via H(x) = psi(x+1) + gamma = psi(x+1) - psi(1) (digamma_real).
  if (!std::isfinite(arg) || arg < 0.0) return std::nullopt;
  if (arg == std::floor(arg)) {
    if (arg > 1000000.0) return std::nullopt;
    double harmonic = 0.0;
    for (long long k = 1; k <= static_cast<long long>(arg); ++k) harmonic += 1.0 / k;
    return harmonic;
  }
  const auto psi_next = digamma_real(arg + 1.0);
  const auto psi_one = digamma_real(1.0);
  if (!psi_next || !psi_one || !std::isfinite(*psi_next - *psi_one)) return std::nullopt;
  return *psi_next - *psi_one;
}

/**
 * @details Digitiza um FnKind de um argumento em double, distinguindo valor, erro de domínio e não-suporte.
 * @param kind Função a digitizar.
 * @param arg Argumento em double.
 * @return Digitização com checagens de domínio (Log≤0, inversas fora de [-1,1]) e tabela std::.
 * @note Roteador único de digitização 1-arg: `fn_double` (optional<double>) é adaptador dele.
 */
FnDigitization digitize_fn(FnKind kind, double arg) {
  if (kind == FnKind::Log && arg <= 0.0) return FnDigitization{FnDigitization::Status::DomainError};
  const double magnitude = std::fabs(arg);
  if ((kind == FnKind::ArcSin || kind == FnKind::ArcCos) && magnitude > 1.0)
    return FnDigitization{FnDigitization::Status::DomainError};
  // Casos especiais (helpers acima) antes da tabela std::.
  if (kind == FnKind::Si || kind == FnKind::Ci || kind == FnKind::Ei || kind == FnKind::LambertW ||
      kind == FnKind::LambertWm1 || kind == FnKind::Zeta || kind == FnKind::HarmonicNumber) {
    const std::optional<double> v =
        kind == FnKind::Si ? si_taylor(arg)
        : kind == FnKind::Ci ? ci_series(arg)
        : kind == FnKind::Ei ? ei_series(arg)
        : kind == FnKind::LambertW ? lambert_w_principal(arg)
        : kind == FnKind::LambertWm1 ? lambert_w_minus1(arg)
        : kind == FnKind::Zeta ? zeta_value(arg)
        : harmonic_number_value(arg);
    // REVIEW(defect)[LIKELY]: Si/Ei/Zeta/HarmonicNumber returning nullopt for non-convergence/caps (e.g. |arg| large) -> DomainError, though the argument is in the domain; expected Unsupported (as Erfi does) or a distinct cap status.
    if (!v) return FnDigitization{FnDigitization::Status::DomainError};
    const double result = *v;
    if (!std::isfinite(result)) return FnDigitization{FnDigitization::Status::DomainError};
    return FnDigitization{FnDigitization::Status::Value, result};
  }
  // Tabela de despacho std:: (indexada por FnKind; nullptr = nao-stdlib).
  // Ordem: None, Sin, Cos, Tan, ArcSin, ArcCos, ArcTan, Sinh, Cosh, Tanh,
  // Exp, Log, Gamma, Abs, Erf, Floor, Sign, BigO, Binomial, HarmonicNumber,
  // Zeta, PolyGamma, Beta, Si, Ei, LambertW, LambertWm1, ZetaDeriv.
  using StdFn = double (*)(double);
  static constexpr StdFn kStdlib[] = {
      nullptr, &std::sin, &std::cos, &std::tan, &std::asin, &std::acos, &std::atan,
      &std::sinh, &std::cosh, &std::tanh, &std::exp, &std::log, &std::tgamma,
      nullptr, &std::erf, &std::floor, nullptr,
      nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
      nullptr, nullptr, nullptr,
  };
  static_assert(sizeof(kStdlib) / sizeof(kStdlib[0]) == 28,
                "digitize_fn: tabela stdlib fora de sincronia com FnKind");
  /* [ARCSINH/ARCCOSH] inversas hiperbólicas via std::asinh/std::acosh (libm);
   * arccosh só para x >= 1 (domínio real) — fora dele DomainError, nunca NaN
   * publicado. arcsinh(1) = log(1+sqrt(2)) cai aqui (std::asinh). */
  if (kind == FnKind::ArcSinh) {
    if (!std::isfinite(arg)) return FnDigitization{FnDigitization::Status::DomainError};
    const double result = std::asinh(arg);
    return std::isfinite(result) ? FnDigitization{FnDigitization::Status::Value, result}
                                 : FnDigitization{FnDigitization::Status::DomainError};
  }
  if (kind == FnKind::ArcCosh) {
    if (arg < 1.0 || !std::isfinite(arg)) return FnDigitization{FnDigitization::Status::DomainError};
    const double result = std::acosh(arg);
    return std::isfinite(result) ? FnDigitization{FnDigitization::Status::Value, result}
                                 : FnDigitization{FnDigitization::Status::DomainError};
  }
  /* [ARCTANH] inversa hiperbólica via std::atanh (libm); domínio real |x| < 1 —
   * fora dele DomainError, nunca NaN publicado (singularidades em ±1). */
  if (kind == FnKind::ArcTanh) {
    if (std::fabs(arg) >= 1.0 || !std::isfinite(arg)) return FnDigitization{FnDigitization::Status::DomainError};
    const double result = std::atanh(arg);
    return std::isfinite(result) ? FnDigitization{FnDigitization::Status::Value, result}
                                 : FnDigitization{FnDigitization::Status::DomainError};
  }
  if (kind == FnKind::Erfi) {
    // Série de Taylor por recorrência com cota de cauda geométrica
    // (erfi_taylor, |x| <= 10); fora disso ausência honesta (Unsupported).
    const std::optional<double> value = erfi_taylor(arg);
    if (!value) return FnDigitization{FnDigitization::Status::Unsupported};
    return FnDigitization{FnDigitization::Status::Value, *value};
  }
  if (kind == FnKind::Abs) {
    return FnDigitization{FnDigitization::Status::Value, std::fabs(arg)};
  }
  // Sign/Ceiling vivem FORA da tabela stdlib (nullptr) e DEVEM vir antes da guarda
  // de tabela: o caso Sign estava depois dela e era código morto (numv_eval(Sign(x))
  // recusava sempre). Ceiling (append-only após ZetaDeriv, índice >= 28) idem.
  if (kind == FnKind::Sign) {
    return FnDigitization{FnDigitization::Status::Value,
                          arg > 0.0 ? 1.0 : arg < 0.0 ? -1.0 : 0.0};
  }
  if (kind == FnKind::Ceiling) {
    if (!std::isfinite(arg)) return FnDigitization{FnDigitization::Status::DomainError};
    return FnDigitization{FnDigitization::Status::Value, std::ceil(arg)};
  }
  const std::size_t index = static_cast<std::size_t>(kind);
  if (index >= sizeof(kStdlib) / sizeof(kStdlib[0]) || kStdlib[index] == nullptr)
    return FnDigitization{FnDigitization::Status::Unsupported};
  const double result = kStdlib[index](arg);
  if (!std::isfinite(result)) return FnDigitization{FnDigitization::Status::DomainError};
  return FnDigitization{FnDigitization::Status::Value, result};
}

std::optional<Rational> fn_notable_value(FnKind kind, const Rational& argument) {
  // [CAT-C] Pontos notáveis via CATÁLOGO canônico (TRA-43 ≡ TRA-11: donos duplicados fundidos
  // em src/internal/fn_catalog.cpp — mesmo dado, uma só verdade). Abs/Floor permanecem locais:
  // são folds estruturais fora da noção de família transcendental (inventário §7.3).
  if (argument.is_zero()) {
    if (kind == FnKind::Abs || kind == FnKind::Floor) return Rational(0);
    const auto spec = internal::fn_spec(kind);
    if (!spec) return std::nullopt;   // arccos(0)=pi/2 nao é racional: ausencia honesta
    if (spec->at_zero == internal::NotableAtZero::Zero) return Rational(0);
    if (spec->at_zero == internal::NotableAtZero::One) return Rational(1);
    return std::nullopt;
  }
  const auto spec = internal::fn_spec(kind);
  if (spec && spec->log_at_one && argument.is_one()) return Rational(0);   // log(1) = 0
  return std::nullopt;
}

std::optional<Rational> exact_power(const Rational& base, long long exponent) {
  if (exponent == 0) return Rational(1);
  if (exponent > 64 || exponent < -64) return std::nullopt;
  const bool negative_exponent = exponent < 0;
  const unsigned magnitude = static_cast<unsigned>(negative_exponent ? -exponent : exponent);
  if (base.is_zero() && negative_exponent) return std::nullopt;   // 0^-m: fora do dominio
  // [SHC-046] Guard de word-size da BASE antes de exponentiar: mesmo teto-canônico do vizinho
  // integer_root acima (bit_length > 4096 => ausência declarada). Sem ele, base gigante virava
  // bigint sem cota (até ~262k bits em |exp|=64); agora é AUSÊNCIA honesta, nunca valor fabricado.
  if (base.numerator().bit_length() > 4096 || base.denominator().bit_length() > 4096)
    return std::nullopt;
  Integer numerator = base.numerator().pow(magnitude);
  Integer denominator = base.denominator().pow(magnitude);
  if (negative_exponent) return Rational(denominator, numerator);
  // Sinal de bases NEGATIVAS: Integer::pow já preserva o sinal (expoente ímpar fica negativo,
  // par vira positivo) e Rational normaliza — qualquer flip extra aqui seria flip duplo.
  return Rational(numerator, denominator);
}

namespace {

/**
 * @details Calcula a raiz n-ésima inteira exata de um inteiro.
 * @return Raiz inteira exata, ou std::nullopt quando não é potência perfeita ou fora do teto.
 */
std::optional<Integer> integer_root(const Integer& value, unsigned degree) {
  if (degree < 2) return value;
  if (value.is_zero()) return Integer(0);
  if (value.is_negative() && degree % 2 == 0) return std::nullopt;   // par sobre negativo: ℝ
  const bool negative = value.is_negative();
  const Integer magnitude = value.abs();
  if (magnitude.bit_length() > 4096) return std::nullopt;            // teto de recursos: ausência
  Integer low(0);
  Integer high = Integer(2).pow(static_cast<unsigned>((magnitude.bit_length() + degree - 1) / degree + 1));
  while (low < high) {
    Integer mid = (low + high) / Integer(2);
    if (mid.pow(degree) < magnitude) low = mid + Integer(1);
    else high = mid;
  }
  if (low.pow(degree) != magnitude) return std::nullopt;   // não é potência perfeita: ausência
  return negative ? -low : low;
}

}  // namespace

std::optional<Rational> exact_rational_power(const Rational& base, const Rational& exponent) {
  const Integer& degree = exponent.denominator();
  const Integer& power = exponent.numerator();
  if (!power.fits_long_long() || degree > Integer(64)) return std::nullopt;
  const auto root_num = integer_root(base.numerator(), static_cast<unsigned>(degree.to_long_long()));
  const auto root_den = integer_root(base.denominator(), static_cast<unsigned>(degree.to_long_long()));
  if (!root_num || !root_den || root_den->is_zero()) return std::nullopt;
  const auto root = exact_power(Rational(*root_num, *root_den), power.to_long_long());
  if (!root) return std::nullopt;
  // Auto-conferência: (candidato)^n deve reproduzir base^m — defesa barata contra erro de sinal/raiz.
  const auto raised = exact_power(*root, degree.to_long_long());
  const auto target = exact_power(base, power.to_long_long());
  if (!raised || !target || *raised != *target) return std::nullopt;
  return root;
}

/**
 * @details Calcula a derivada de zeta(s) pela derivada da Euler–Maclaurin.
 * @return Valor de zeta'(s), ou std::nullopt para s não finito ou s=1.
 */
std::optional<double> zeta_prime_euler_maclaurin(double s) {
  if (!std::isfinite(s) || s == 1.0) return std::nullopt;
  constexpr int kN = 20;
  const double log_n = std::log(static_cast<double>(kN));
  double result = 0.0;
  for (int k = 1; k < kN; ++k) result -= std::log(static_cast<double>(k)) * std::pow(static_cast<double>(k), -s);
  const double h = s - 1.0;
  if (std::fabs(h) < 0.01) {
    // d/dh[1/h] + d/dh[expm1(-hL)/h] = -1/h² + Σ_{j>=2} (-L)^j (j-1) h^{j-2}/j!
    result -= 1.0 / (h * h);
    double power = 1.0;  // (-L)^j
    double fact = 1.0;
    for (int j = 1; j <= 6; ++j) {
      power *= -log_n;
      fact *= static_cast<double>(j);
      if (j >= 2) result += power * static_cast<double>(j - 1) / fact * std::pow(h, j - 2);
    }
  } else {
    result += -1.0 / (h * h) +
              (-log_n * std::exp(-h * log_n) * h - std::expm1(-h * log_n)) / (h * h);
  }
  result -= 0.5 * log_n * std::pow(static_cast<double>(kN), -s);
  for (int m = 1; m <= 8; ++m) {
    // (s)_{2m-1} e sua derivada SEM fator 1/(s+j): a soma sobre j exclui o fator
    // (s+j) de cada termo — em s=0, (s)_{2m-1}·Σ1/(s+j) seria 0·∞ (medido).
    double rising = 1.0, rising_deriv = 0.0;
    for (int i = 0; i <= 2 * m - 2; ++i) rising *= (s + i);
    for (int j = 0; j <= 2 * m - 2; ++j) {
      double term = 1.0;
      for (int i = 0; i <= 2 * m - 2; ++i)
        if (i != j) term *= (s + i);
      rising_deriv += term;
    }
    double factorial = 1.0;
    for (int i = 2; i <= 2 * m; ++i) factorial *= static_cast<double>(i);
    result += kBernoulliEven[m - 1] / factorial * std::pow(static_cast<double>(kN), -s - 2.0 * m + 1.0) *
              (rising_deriv - rising * log_n);
  }
  return std::isfinite(result) ? std::optional<double>(result) : std::nullopt;
}

/**
 * @details Calcula digamma psi(z) para z>0 por recorrência e assintótica.
 * @return Valor de psi(z), ou std::nullopt para z não positivo ou não finito.
 */
std::optional<double> digamma_positive(double z) {
  if (!std::isfinite(z) || z <= 0.0) return std::nullopt;
  double shift = 0.0;
  while (z < 8.0) { shift += 1.0 / z; z += 1.0; }
  double value = std::log(z) - 1.0 / (2.0 * z);
  double power = 1.0 / (z * z);
  for (int m = 1; m <= 8; ++m) {
    value -= kBernoulliEven[m - 1] / (2.0 * m) * power;
    power /= (z * z);
  }
  return std::isfinite(value) ? std::optional<double>(value - shift) : std::nullopt;
}

// REVIEW(defect)[CONFIRMED]: digamma_real(-1e10.5) (or PolyGamma(0, z) for large negative non-integer z) -> while (z <= 0.0) { z += 1.0; } needs ~1e10 iterations (polygamma_real's z < -2000 guard is bypassed by its order==0 delegation before the guard); expected a cap/refusal like polygamma_real.
std::optional<double> digamma_real(double z) {
  if (!std::isfinite(z) || (z == std::floor(z) && z <= 0.0)) return std::nullopt;  // polo de Γ
  if (z > 0.0) return digamma_positive(z);
  // z<0 não-polo: sobe por recorrência ψ(z) = ψ(z+n) − Σ_{k=0}^{n−1} 1/(z+k) até z+n>0.
  double shift = 0.0;
  while (z <= 0.0) { shift += 1.0 / z; z += 1.0; }
  const auto value = digamma_positive(z);
  return value ? std::optional<double>(*value - shift) : std::nullopt;
}

std::optional<double> polygamma_real(int order, double z) {
  // [C-F15] Poligama de ordem m>=1: recorrência ψ_m(z+1) = ψ_m(z) + (-1)^m m! / z^{m+1}
  // até z>=8, depois assintótica derivada termo a termo da assintótica de ψ
  // (ln z - 1/(2z) - Σ B_{2k}/(2k z^{2k})):
  //   ψ_m(z) ~ (-1)^{m+1} (m-1)! [ z^{-m} + (m/2) z^{-(m+1)}
  //         + Σ_{k>=1} B_{2k} (m+2k-1)! / (2k (2k-1)! (m-1)!) z^{-(m+2k)} ]
  // Ordem 0 delega a digamma_real (dona única de ψ). Polos: z inteiro <= 0.
  if (!std::isfinite(z) || order < 0 || order > 10) return std::nullopt;
  if (order == 0) return digamma_real(z);
  if (z == std::floor(z) && z <= 0.0) return std::nullopt;  // polo de Γ
  if (z < -2000.0) return std::nullopt;  // teto de recorrência: ausência honesta
  const auto factorial_double = [](int n) {
    double f = 1.0;
    for (int i = 2; i <= n; ++i) f *= static_cast<double>(i);
    return f;
  };
  const double sign_m1 = (order % 2 == 1) ? 1.0 : -1.0;  // (-1)^{m+1}
  const double fact_m = factorial_double(order);
  double shift = 0.0;
  double zz = z;
  for (int steps = 0; zz < 8.0; ++steps) {
    if (steps > 10000) return std::nullopt;
    shift += sign_m1 * fact_m * std::pow(zz, -static_cast<double>(order) - 1.0);
    zz += 1.0;
  }
  double bracket = std::pow(zz, -static_cast<double>(order)) +
                   (static_cast<double>(order) / 2.0) * std::pow(zz, -static_cast<double>(order) - 1.0);
  double power = std::pow(zz, -static_cast<double>(order) - 2.0);  // k=1: z^{-(m+2)}
  for (int k = 1; k <= 8; ++k) {
    const double coeff = factorial_double(order + 2 * k - 1) /
                         (2.0 * static_cast<double>(k) * factorial_double(2 * k - 1) *
                          factorial_double(order - 1));
    bracket += kBernoulliEven[k - 1] * coeff * power;
    power /= (zz * zz);
  }
  const double value = sign_m1 * factorial_double(order - 1) * bracket + shift;
  return std::isfinite(value) ? std::optional<double>(value) : std::nullopt;
}

std::optional<double> trigamma_real(double z) {
  // Wrapper de compatibilidade: ψ₁ é o caso m=1 de polygamma_real.
  return polygamma_real(1, z);
}

/**
 * @details Calcula a derivada de zeta(s) para s<0 por reflexão.
 * @return Valor de zeta'(s), ou std::nullopt fora do domínio ou sem valor finito.
 */
std::optional<double> zeta_prime_reflected(double s) {
  if (!std::isfinite(s) || s >= 0.0) return std::nullopt;
  const double t = 1.0 - s;
  if (s == std::floor(s) && std::fmod(s, 2.0) == 0.0) {  // s = -2n
    const long long n = static_cast<long long>(-s / 2.0);
    if (n < 1 || n > 100) return std::nullopt;
    const auto zeta_odd = zeta_euler_maclaurin(2.0 * n + 1.0);
    if (!zeta_odd) return std::nullopt;
    double factorial = 1.0, two_pow = 1.0;
    for (long long k = 2; k <= 2 * n; ++k) factorial *= static_cast<double>(k);
    for (long long k = 0; k < 2 * n; ++k) two_pow *= 2.0;
    const double coeff = ((n % 2 == 1) ? -1.0 : 1.0) * factorial / (2.0 * two_pow);
    return coeff * std::pow(std::numbers::pi_v<double>, -2.0 * n) * *zeta_odd;
  }
  const auto zeta_t = zeta_euler_maclaurin(t);
  const auto zeta_prime_t = zeta_prime_euler_maclaurin(t);
  const auto psi_t = digamma_positive(t);
  if (!zeta_t || !zeta_prime_t || !psi_t || *zeta_t == 0.0) return std::nullopt;
  const double zeta_s = std::pow(2.0, s) * std::pow(std::numbers::pi_v<double>, s - 1.0) *
                        std::sin(std::numbers::pi_v<double> * s / 2.0) * std::tgamma(t) * *zeta_t;
  const double log_deriv = std::log(2.0) + std::log(std::numbers::pi_v<double>) +
                           (std::numbers::pi_v<double> / 2.0) / std::tan(std::numbers::pi_v<double> * s / 2.0) - *psi_t -
                           *zeta_prime_t / *zeta_t;
  return std::isfinite(zeta_s * log_deriv) ? std::optional<double>(zeta_s * log_deriv)
                                            : std::nullopt;
}

/**
 * @details Calcula a segunda derivada de zeta(s) pela segunda derivada da Euler–Maclaurin.
 * @return Valor de zeta''(s), ou std::nullopt para s não finito ou s=1.
 */
std::optional<double> zeta_double_prime_euler_maclaurin(double s) {
  if (!std::isfinite(s) || s == 1.0) return std::nullopt;
  constexpr int kN = 60;
  const double log_n = std::log(static_cast<double>(kN));
  double result = 0.0;
  for (int k = 1; k < kN; ++k) {
    const double lk = std::log(static_cast<double>(k));
    result += lk * lk * std::pow(static_cast<double>(k), -s);
  }
  const double h = s - 1.0;
  if (std::fabs(h) < 0.01) {
    result += 2.0 / (h * h * h);
    double power = 1.0, fact = 1.0;
    for (int j = 1; j <= 7; ++j) {
      power *= -log_n;
      fact *= static_cast<double>(j);
      if (j >= 3) result += power * static_cast<double>((j - 1) * (j - 2)) / fact * std::pow(h, j - 3);
    }
  } else {
    const double n1 = -log_n * std::exp(-h * log_n) * h - std::expm1(-h * log_n);
    result += 2.0 / (h * h * h) +
              (log_n * log_n * h * h * std::exp(-h * log_n) - 2.0 * n1) / (h * h * h);
  }
  result += 0.5 * log_n * log_n * std::pow(static_cast<double>(kN), -s);
  for (int m = 1; m <= 12; ++m) {
    double rising = 1.0, rising_deriv = 0.0, rising_second = 0.0;
    for (int i = 0; i <= 2 * m - 2; ++i) rising *= (s + i);
    for (int j = 0; j <= 2 * m - 2; ++j) {
      double term = 1.0;
      for (int i = 0; i <= 2 * m - 2; ++i) if (i != j) term *= (s + i);
      rising_deriv += term;
    }
    for (int j = 0; j <= 2 * m - 2; ++j)
      for (int k = j + 1; k <= 2 * m - 2; ++k) {
        double term = 1.0;
        for (int i = 0; i <= 2 * m - 2; ++i) if (i != j && i != k) term *= (s + i);
        rising_second += term;
      }
    double factorial = 1.0;
    for (int i = 2; i <= 2 * m; ++i) factorial *= static_cast<double>(i);
    result += kBernoulliEven[m - 1] / factorial * std::pow(static_cast<double>(kN), -s - 2.0 * m + 1.0) *
              (rising_second - 2.0 * rising_deriv * log_n + rising * log_n * log_n);
  }
  return std::isfinite(result) ? std::optional<double>(result) : std::nullopt;
}

/**
 * @details Calcula a segunda derivada de zeta(s) para s<0 por reflexão.
 * @return Valor de zeta''(s), ou std::nullopt fora do domínio ou sem valor finito.
 */
std::optional<double> zeta_double_prime_reflected(double s) {
  if (!std::isfinite(s) || s >= 0.0) return std::nullopt;
  const double t = 1.0 - s;
  if (s == std::floor(s) && std::fmod(s, 2.0) == 0.0) {  // s = -2n
    const long long n = static_cast<long long>(-s / 2.0);
    if (n < 1 || n > 100) return std::nullopt;
    const auto zeta_odd = zeta_euler_maclaurin(2.0 * n + 1.0);
    const auto zeta_prime_odd = zeta_prime_euler_maclaurin(2.0 * n + 1.0);
    const auto psi_odd = digamma_real(2.0 * n + 1.0);
    if (!zeta_odd || !zeta_prime_odd || !psi_odd || *zeta_odd == 0.0) return std::nullopt;
    double factorial = 1.0, two_pow = 1.0;
    for (long long k = 2; k <= 2 * n; ++k) factorial *= static_cast<double>(k);
    for (long long k = 0; k < 2 * n; ++k) two_pow *= 2.0;
    const double coeff = ((n % 2 == 1) ? -1.0 : 1.0) * factorial / (two_pow * std::pow(std::numbers::pi_v<double>, 2.0 * n));
    const double bracket = std::log(2.0 * std::numbers::pi_v<double>) - *psi_odd - *zeta_prime_odd / *zeta_odd;
    return std::isfinite(coeff * *zeta_odd * bracket)
               ? std::optional<double>(coeff * *zeta_odd * bracket)
               : std::nullopt;
  }
  const auto zeta_t = zeta_euler_maclaurin(t);
  const auto zeta_prime_t = zeta_prime_euler_maclaurin(t);
  const auto zeta_pp_t = zeta_double_prime_euler_maclaurin(t);
  const auto psi_t = digamma_real(t);
  const auto tri_t = trigamma_real(t);
  if (!zeta_t || !zeta_prime_t || !zeta_pp_t || !psi_t || !tri_t || *zeta_t == 0.0)
    return std::nullopt;
  const double zeta_s = std::pow(2.0, s) * std::pow(std::numbers::pi_v<double>, s - 1.0) *
                        std::sin(std::numbers::pi_v<double> * s / 2.0) * std::tgamma(t) * *zeta_t;
  const double half_pi = std::numbers::pi_v<double> / 2.0;
  const double L = std::log(2.0) + std::log(std::numbers::pi_v<double>) + half_pi / std::tan(half_pi * s) - *psi_t;
  const double Lp = -half_pi * half_pi / (std::sin(half_pi * s) * std::sin(half_pi * s)) + *tri_t;
  const double value = zeta_s * (L * L + Lp - 2.0 * L * (*zeta_prime_t / *zeta_t) +
                                 *zeta_pp_t / *zeta_t);
  return std::isfinite(value) ? std::optional<double>(value) : std::nullopt;
}

namespace {
double zeta_fact(int n) {
  double f = 1.0;
  for (int i = 2; i <= n; ++i) f *= static_cast<double>(i);
  return f;
}
double zeta_comb(int n, int k) {
  if (k < 0 || k > n) return 0.0;
  double c = 1.0;
  for (int i = 1; i <= k; ++i) c = c * static_cast<double>(n - k + i) / static_cast<double>(i);
  return c;
}
}  // namespace

/**
 * @details Derivada k-ésima (k=3..8) de zeta(s) pela derivada da Euler–Maclaurin, s>=0.
 * @return Valor de zeta^{(k)}(s), ou std::nullopt para s não finito, s=1 ou k fora de 3..8.
 * @note Mesma expansão de zeta_euler_maclaurin (N=60, B até B24) derivada k vezes:
 *   termo do polo e^{-h·ln N}/h por Leibniz; termo de Bernoulli por Leibniz entre
 *   o polinômio crescente (s)_{2m-1} (coeficientes iterados) e o fator exponencial.
 */
std::optional<double> zeta_kth_euler_maclaurin(int k, double s) {
  if (!std::isfinite(s) || s == 1.0 || k < 3 || k > 8) return std::nullopt;
  constexpr int kN = 60;
  constexpr int kM = 12;
  const double log_n = std::log(static_cast<double>(kN));
  const double h = s - 1.0;
  double result = 0.0;
  for (int kk = 1; kk < kN; ++kk)
    result += std::pow(-std::log(static_cast<double>(kk)), k) * std::pow(static_cast<double>(kk), -s);
  const double exp_factor = std::exp(-log_n * h);
  for (int i = 0; i <= k; ++i)
    result += zeta_comb(k, i) * std::pow(-log_n, i) * exp_factor * std::pow(-1.0, k - i) *
              zeta_fact(k - i) * std::pow(h, -(k - i) - 1.0);
  result += 0.5 * std::pow(-log_n, k) * std::pow(static_cast<double>(kN), -s);
  for (int m = 1; m <= kM; ++m) {
    const int degree = 2 * m - 1;
    std::vector<double> coeff{1.0};
    for (int ii = 0; ii < degree; ++ii) {
      std::vector<double> next(coeff.size() + 1, 0.0);
      for (std::size_t p = 0; p < coeff.size(); ++p) {
        next[p] += coeff[p] * static_cast<double>(ii);
        next[p + 1] += coeff[p];
      }
      coeff = std::move(next);
    }
    double term = 0.0;
    for (int i = 0; i <= k; ++i) {
      double rising_deriv = 0.0;
      for (int p = i; p < static_cast<int>(coeff.size()); ++p)
        rising_deriv += coeff[static_cast<std::size_t>(p)] * (zeta_fact(p) / zeta_fact(p - i)) *
                        std::pow(s, p - i);
      term += zeta_comb(k, i) * rising_deriv * std::pow(-log_n, k - i);
    }
    result += kBernoulliEven[m - 1] / zeta_fact(2 * m) *
              std::pow(static_cast<double>(kN), -s - 2.0 * static_cast<double>(m) + 1.0) * term;
  }
  return std::isfinite(result) ? std::optional<double>(result) : std::nullopt;
}

/**
 * @details Derivada k-ésima (k=3..8) de zeta(s) para s<0 pela equação funcional.
 * @return Valor de zeta^{(k)}(s), ou std::nullopt para s>=0, não finito ou k fora de 3..8.
 * @note ζ(s) = A(s)·Γ(1-s)·ζ(1-s): Leibniz sobre os três fatores, com d^jΓ(1-s)
 *   via polinômios de Bell de ψ(t), ψ₁(t), … e ζ^{(ℓ)}(1-s) pela Euler–Maclaurin.
 *   Só a direção s<0 -> t=1-s>1 (orientada, nunca inversa).
 */
std::optional<double> zeta_kth_reflected(int k, double s) {
  if (!std::isfinite(s) || s >= 0.0 || k < 3 || k > 8) return std::nullopt;
  const double t = 1.0 - s;
  if (t > 170.0) return std::nullopt;
  std::vector<std::optional<double>> zeta_t_deriv(static_cast<std::size_t>(k) + 1);
  zeta_t_deriv[0] = zeta_euler_maclaurin(t);
  zeta_t_deriv[1] = zeta_prime_euler_maclaurin(t);
  zeta_t_deriv[2] = zeta_double_prime_euler_maclaurin(t);
  for (int l = 3; l <= k; ++l)
    zeta_t_deriv[static_cast<std::size_t>(l)] = zeta_kth_euler_maclaurin(l, t);
  for (const auto& v : zeta_t_deriv)
    if (!v) return std::nullopt;
  const double gamma_t = std::tgamma(t);
  if (!std::isfinite(gamma_t)) return std::nullopt;
  std::vector<double> bell(static_cast<std::size_t>(k) + 1, 0.0);
  bell[0] = 1.0;
  for (int n = 1; n <= k; ++n) {
    double sum = 0.0;
    for (int i = 1; i <= n; ++i) {
      const auto a_i = polygamma_real(i - 1, t);
      if (!a_i) return std::nullopt;
      sum += zeta_comb(n - 1, i - 1) * *a_i * bell[static_cast<std::size_t>(n - i)];
    }
    bell[static_cast<std::size_t>(n)] = sum;
  }
  const double log_2pi = std::log(2.0 * std::numbers::pi_v<double>);
  double result = 0.0;
  for (int i = 0; i <= k; ++i) {
    double a_deriv = 0.0;
    for (int p = 0; p <= i; ++p) {
      const int q = i - p;
      a_deriv += zeta_comb(i, p) * std::pow(log_2pi, p) * (std::pow(2.0 * std::numbers::pi_v<double>, s) / std::numbers::pi_v<double>) *
                 std::pow(std::numbers::pi_v<double> / 2.0, q) * std::sin(std::numbers::pi_v<double> * s / 2.0 + q * std::numbers::pi_v<double> / 2.0);
    }
    for (int j = 0; j + i <= k; ++j) {
      const int l = k - i - j;
      const double g_deriv =
          (j == 0) ? gamma_t : std::pow(-1.0, j) * gamma_t * bell[static_cast<std::size_t>(j)];
      result += zeta_comb(k, i) * zeta_comb(k - i, j) * a_deriv * g_deriv *
                std::pow(-1.0, l) * *zeta_t_deriv[static_cast<std::size_t>(l)];
    }
  }
  return std::isfinite(result) ? std::optional<double>(result) : std::nullopt;
}

/**
 * @details Avalia zeta_deriv(k, s) para k=1..8 (EM/reflexao); k fora -> Unsupported.
 */
FnDigitization fn_double_2arg_zeta_deriv(double a, double b) {
      if (std::floor(a) != a || a < 1.0 || a > 8.0 || !std::isfinite(b))
        return FnDigitization{FnDigitization::Status::Unsupported};
      const int k = static_cast<int>(a);
      std::optional<double> value;
      if (k == 1) value = b < 0.0 ? zeta_prime_reflected(b) : zeta_prime_euler_maclaurin(b);
      else if (k == 2)
        value = b < 0.0 ? zeta_double_prime_reflected(b) : zeta_double_prime_euler_maclaurin(b);
      else
        value = b < 0.0 ? zeta_kth_reflected(k, b) : zeta_kth_euler_maclaurin(k, b);
      if (!value) return FnDigitization{FnDigitization::Status::DomainError};
      return FnDigitization{FnDigitization::Status::Value, *value};
}

/**
 * @details Avalia Beta(a, b) via lgamma; polos em inteiros <= 0 -> DomainError.
 */
FnDigitization fn_double_2arg_beta(double a, double b) {
      // Via lgamma: Γ(200) já estoura double, mas Beta(200,200) é finito (~1e-119).
      // Polos: a, b ou a+b inteiro ≤ 0 (lgamma devolve ±inf lá — guard explícito).
      auto nonpos_integer = [](double v) { return v == std::floor(v) && v <= 0.0; };
      if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(a + b) ||
          nonpos_integer(a) || nonpos_integer(b) || nonpos_integer(a + b))
        return FnDigitization{FnDigitization::Status::DomainError};
      const double la = std::lgamma(a), lb = std::lgamma(b), lab = std::lgamma(a + b);
      if (!std::isfinite(la) || !std::isfinite(lb) || !std::isfinite(lab))
        return FnDigitization{FnDigitization::Status::DomainError};
      const double value = std::exp(la + lb - lab);
      return std::isfinite(value) ? FnDigitization{FnDigitization::Status::Value, value}
                                  : FnDigitization{FnDigitization::Status::DomainError};
}

/**
 * @details Avalia C(n, k) por produto iterado com simetria k <-> n-k.
 */
FnDigitization fn_double_2arg_binomial(double a, double b) {
      if (!std::isfinite(a) || !std::isfinite(b) || a != std::floor(a) || b != std::floor(b) ||
          a < 0.0 || b < 0.0 || b > a || a > 1000.0)
        return FnDigitization{FnDigitization::Status::DomainError};
      const long long n = static_cast<long long>(a);
      long long k = static_cast<long long>(b);
      if (k > n - k) k = n - k;
      double value = 1.0;
      for (long long i = 1; i <= k; ++i) {
        value = value * static_cast<double>(n - k + i) / static_cast<double>(i);
        if (!std::isfinite(value)) return FnDigitization{FnDigitization::Status::DomainError};
      }
      return FnDigitization{FnDigitization::Status::Value, value};
}

/**
 * @details Avalia PolyGamma de ordem 0..10 (digamma e ordens >= 1 via polygamma_real).
 */
FnDigitization fn_double_2arg_polygamma(double a, double b) {
      if (std::floor(a) != a || a < 0.0 || a > 10.0 || !std::isfinite(b))
        return FnDigitization{FnDigitization::Status::Unsupported};
      const auto value = polygamma_real(static_cast<int>(a), b);
      if (!value) return FnDigitization{FnDigitization::Status::DomainError};  // polo de Γ
      return FnDigitization{FnDigitization::Status::Value, *value};
}

// --- Bessel J/Y [C-F20] -----------------------------------------------------
// J_nu(x) = sum_m (-1)^m (x/2)^{2m+nu} / (m! Gamma(m+nu+1)), recorrencia de
// termos t_{m+1} = -t_m * (x/2)^2 / ((m+1)(m+nu+1)) (mesma disciplina de
// si_taylor/ei_series: teto de termos, parada por termo relativo). Fatia
// declarada: |x| <= 15, |nu| <= 20 (inteiro) ou nu nao-inteiro qualquer com
// Gamma(nu+1) finito; fora disso Unsupported (cancelamento de series de
// potencias para |x| grande nao e coberto — ausencia honesta, nunca valor
// duvidoso). Ordem inteira negativa usa J_{-n}=(-1)^n J_n.
// Nucleo da serie para x > 0 (nu qualquer com Gamma(nu+1) finito).
std::optional<double> bessel_j_series_positive(double nu, double x) {
  const double gamma_nu1 = std::tgamma(nu + 1.0);
  if (!std::isfinite(gamma_nu1) || gamma_nu1 == 0.0) return std::nullopt;
  double term = std::pow(x / 2.0, nu) / gamma_nu1;
  double sum = term;
  for (int m = 0; m < 200; ++m) {
    term = -term * (x / 2.0) * (x / 2.0) / (static_cast<double>(m + 1) * (static_cast<double>(m) + nu + 1.0));
    sum += term;
    if (std::fabs(term) < 1e-16 * (1.0 + std::fabs(sum))) return sum;
  }
  return std::nullopt;
}

std::optional<double> bessel_j_series(double nu, double x) {
  if (!std::isfinite(nu) || !std::isfinite(x) || std::fabs(x) > 15.0) return std::nullopt;
  if (nu == std::floor(nu)) {
    if (nu < -20.0 || nu > 20.0) return std::nullopt;
    const long long n = static_cast<long long>(nu);
    if (x == 0.0) return n == 0 ? std::optional<double>(1.0) : std::optional<double>(0.0);
    const long long m = n < 0 ? -n : n;  // J_{-m}(x)=(-1)^m J_m(x); J_m(-x)=(-1)^m J_m(x)
    const auto base = bessel_j_series_positive(static_cast<double>(m), x < 0.0 ? -x : x);
    if (!base) return std::nullopt;
    const bool odd = (m % 2 != 0);
    const bool flip = odd && (n < 0 || x < 0.0);
    return flip ? std::optional<double>(-*base) : base;
  }
  if (x == 0.0) return nu > 0.0 ? std::optional<double>(0.0) : std::nullopt;
  if (x < 0.0) return std::nullopt;  // nu nao-inteiro: J_nu(-x) e complexo
  return bessel_j_series_positive(nu, x);
}

// Y_n inteiro n >= 0, x > 0. Sementes Y_0/Y_1 por series de potencias com
// numeros harmonicos (DLMF 10.8.2):
//   Y_0(x) = (2/pi)(ln(x/2)+gamma) J_0(x)
//            + (2/pi) sum_{m>=1} (-1)^{m-1} H_m (x/2)^{2m} / (m!^2)
//   Y_1(x) = -Y_0'(x) = -(2/pi)(J_0(x)/x) + (2/pi)(ln(x/2)+gamma) J_1(x)
//            - (2/pi) sum_{m>=1} (-1)^{m-1} H_m * m (x/2)^{2m-1} / (m!^2)
// (gamma = -psi(1); H_m harmonico). Ordens n>=2 pela recorrencia de tres
// termos Y_{k+1} = (2k/x) Y_k - Y_{k-1} (ascendente, estavel para Y).
// Verificado contra mpmath: Y_0(1), Y_1(1), Y_0(2), Y_1(2), Y_2(1).
std::optional<double> bessel_y_integer_series(long long n, double x) {
  if (n < 0 || n > 20 || !(x > 0.0) || x > 15.0 || !std::isfinite(x)) return std::nullopt;
  const auto j0 = bessel_j_series_positive(0.0, x);
  const auto j1 = bessel_j_series_positive(1.0, x);
  if (!j0 || !j1) return std::nullopt;
  const double gamma_euler = -digamma_real(1.0).value_or(0.5772156649015328606);
  const double log_term = std::log(x / 2.0) + gamma_euler;
  double y0_series = 0.0;   // sum_{m>=1} (-1)^{m-1} H_m (x/2)^{2m} / (m!^2)
  double y1_series = 0.0;   // derivada da mesma soma (fator m e expoente 2m-1)
  double harmonic = 0.0;    // H_m acumulado
  double power = (x / 2.0) * (x / 2.0);  // (x/2)^2
  double factorial_sq = 1.0;            // (m!)^2
  for (long long m = 1; m <= 200; ++m) {
    harmonic += 1.0 / static_cast<double>(m);
    factorial_sq *= static_cast<double>(m) * static_cast<double>(m);
    const double sign = (m % 2 != 0) ? 1.0 : -1.0;  // (-1)^{m-1}
    const double t0 = sign * harmonic * power / factorial_sq;
    y0_series += t0;
    y1_series += sign * harmonic * static_cast<double>(m) * (power / (x / 2.0)) / factorial_sq;
    if (std::fabs(t0) < 1e-17 * (1.0 + std::fabs(y0_series))) break;
    if (m == 200) return std::nullopt;
    power *= (x / 2.0) * (x / 2.0);
  }
  const double y0 = (2.0 / std::numbers::pi_v<double>) * log_term * *j0 + (2.0 / std::numbers::pi_v<double>) * y0_series;
  const double y1 = -(2.0 / std::numbers::pi_v<double>) * (*j0 / x) + (2.0 / std::numbers::pi_v<double>) * log_term * *j1 -
                    (2.0 / std::numbers::pi_v<double>) * y1_series;
  if (!std::isfinite(y0) || !std::isfinite(y1)) return std::nullopt;
  if (n == 0) return std::optional<double>(y0);
  if (n == 1) return std::optional<double>(y1);
  double prev = y0, current = y1;
  for (long long k = 1; k < n; ++k) {
    const double next = (2.0 * static_cast<double>(k) / x) * current - prev;
    if (!std::isfinite(next)) return std::nullopt;
    prev = current;
    current = next;
  }
  return std::optional<double>(current);
}

FnDigitization fn_double_2arg_bessel_j(double nu, double x) {
  if (!std::isfinite(nu) || !std::isfinite(x)) return FnDigitization{FnDigitization::Status::DomainError};
  const auto value = bessel_j_series(nu, x);
  if (!value) {
    const bool outside = std::fabs(x) > 15.0 || (nu == std::floor(nu) && (nu < -20.0 || nu > 20.0));
    return FnDigitization{outside ? FnDigitization::Status::Unsupported : FnDigitization::Status::DomainError};
  }
  return FnDigitization{FnDigitization::Status::Value, *value};
}

FnDigitization fn_double_2arg_bessel_y(double nu, double x) {
  if (!std::isfinite(nu) || !std::isfinite(x) || x <= 0.0)
    return FnDigitization{FnDigitization::Status::DomainError};  // Y: dominio real x > 0
  if (nu == std::floor(nu)) {
    if (nu < -20.0 || nu > 20.0) return FnDigitization{FnDigitization::Status::Unsupported};
    const long long n = static_cast<long long>(nu);
    const auto value = bessel_y_integer_series(n < 0 ? -n : n, x);
    if (!value) return FnDigitization{FnDigitization::Status::DomainError};
    return FnDigitization{FnDigitization::Status::Value, (n < 0 && n % 2 != 0) ? -*value : *value};
  }
  const double sin_nu_pi = std::sin(std::numbers::pi_v<double> * nu);
  // REVIEW(unhandled)[LIKELY]: BesselY(nu, x) with nu within ~3e-13 of an integer (e.g. 1+1e-13) -> DomainError, though Y_nu(x) is finite and the integer branch handles the integer itself; expected the integer value/formula or a stability-bounded refusal distinct from a domain error.
  if (std::fabs(sin_nu_pi) < 1e-12) return FnDigitization{FnDigitization::Status::DomainError};
  const auto j_plus = bessel_j_series(nu, x);
  const auto j_minus = bessel_j_series(-nu, x);
  if (!j_plus || !j_minus) return FnDigitization{FnDigitization::Status::DomainError};
  const double value = (*j_plus * std::cos(std::numbers::pi_v<double> * nu) - *j_minus) / sin_nu_pi;
  return std::isfinite(value) ? FnDigitization{FnDigitization::Status::Value, value}
                              : FnDigitization{FnDigitization::Status::DomainError};
}

FnDigitization fn_double_2arg(FnKind kind, double a, double b) {
  switch (kind) {
    case FnKind::BesselJ: return fn_double_2arg_bessel_j(a, b);
    case FnKind::BesselY: return fn_double_2arg_bessel_y(a, b);
    case FnKind::ZetaDeriv: return fn_double_2arg_zeta_deriv(a, b);
    case FnKind::Beta: return fn_double_2arg_beta(a, b);
    case FnKind::Binomial: return fn_double_2arg_binomial(a, b);
    case FnKind::PolyGamma: return fn_double_2arg_polygamma(a, b);
    // Demais FnKind: nenhum é digitizável com dois doubles — um nó
    // Calculus::Integral (integrando+variável) não é um par numérico;
    // os unários e as relações/lógicas não têm forma bivariada. Unsupported
    // é a resposta honesta para todos.
    case FnKind::None:
    case FnKind::Sin:
    case FnKind::Cos:
    case FnKind::Tan:
    case FnKind::ArcSin:
    case FnKind::ArcCos:
    case FnKind::ArcTan:
    case FnKind::Sinh:
    case FnKind::Cosh:
    case FnKind::Tanh:
    case FnKind::Exp:
    case FnKind::Log:
    case FnKind::Gamma:
    case FnKind::Abs:
    case FnKind::Erf:
    case FnKind::Floor:
    case FnKind::Sign:
    case FnKind::BigO:
    case FnKind::HarmonicNumber:
    case FnKind::Zeta:
    case FnKind::Si:
    case FnKind::Ei:
    case FnKind::Erfi:
    case FnKind::LambertW:
    case FnKind::LambertWm1:
    case FnKind::Ceiling:
    default: return FnDigitization{FnDigitization::Status::Unsupported};
  
  }
}


namespace {

/**
 * @details Verifica se node é o símbolo da variável, com guarda para nulo.
 * @return true quando ambos são símbolos com a mesma identidade.
 */
bool same_symbol(const Expression& node, const Expression& var) {
  // var nula é CONVENÇÃO estabelecida: "sem variável a amostrar" (objective_at amostra
  // pós-substituição). Nenhum símbolo casa com var nula — guarda antes de type() (a guarda
  // de Expression::type() trapa em nulo; a suposição de não-nulo era latente aqui).
  if (var.is_null() || node.is_null()) return false;
  return var.type() == identity_of(AtomicNodeType::Symbol) && node.type() == identity_of(AtomicNodeType::Symbol) &&
         node.symbol_identity() == var.symbol_identity();
}

/**
 * @details Converte a razão de inteiros em double sem teto long long.
 * @return Valor double da razão, ou NaN quando o expoente sai do alcance.
 */
double integer_ratio_double(const Integer& numerator, const Integer& denominator) {
  if (denominator.is_zero()) return std::numeric_limits<double>::quiet_NaN();
  Integer a = numerator;
  Integer b = denominator;
  const bool negative = a.is_negative() != b.is_negative();
  if (a.is_negative()) a = -a;
  if (b.is_negative()) b = -b;
  if (a.is_zero()) return negative ? -0.0 : 0.0;
  const Integer quotient = a / b;
  // Quociente com >53 bits ainda cabe em double (ex.: 2^60/3): escala por
  // potência de 2 e recompõe com ldexp. NaN só quando o expoente sai do alcance.
  int scale_exp = 0;
  Integer scaled_quotient = quotient;
  while (scaled_quotient.bit_length() > 53) {
    scaled_quotient = scaled_quotient / Integer{2};
    ++scale_exp;
  }
  if (scale_exp > 971) return std::numeric_limits<double>::quiet_NaN();
  const Integer remainder = a % b;
  double accumulated = static_cast<double>(scaled_quotient.to_long_long());   // ≤53 bits
  // Fração remainder/b em [0,1) por expansão binária. O teto de passos precisa cobrir
  // o deslocamento até o primeiro bit significativo: 1/2^500 só produz bits após 500
  // dobramentos — 60 passos devolviam 0. Teto: deslocamento + 64 bits de precisão.
  Integer rest = remainder;
  const Integer two(2);
  double scale = 0.5;
  const int max_steps =
      static_cast<int>(a.bit_length()) + static_cast<int>(b.bit_length()) + 64;
  for (int step = 0; step < max_steps && !rest.is_zero(); ++step) {
    rest = rest * two;
    if (!(rest < b)) {
      rest = rest - b;
      accumulated += scale;
    }
    scale *= 0.5;
  }
  // Recompõe o expoente descartado ao reduzir o quociente a 53 bits: sem o ldexp,
  // 2^500/1 devolvia 2^52 e 2^60/3 só funcionava por coincidência de escala pequena.
  // (Com scale_exp > 0 a fração <1 fica abaixo de um ulp do quociente escalado.)
  const double recomposed = std::ldexp(accumulated, scale_exp);
  return negative ? -recomposed : recomposed;
}

/**
 * @details Converte um racional em double, usando divisão exata de Integer além da ilha long long.
 * @return Valor double, ou NaN quando fora do alcance.
 */
double rational_double(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
    // [SPRINT-0/DEF-1] Além da ilha long long: divisão EXATA pela infra de Integer (laços não
    // limitados): parte inteira truncada + fração truncada em 60 dígitos binários (erro <2^-60,
    // dominado pela unidade decimal já declarada na cota — contexto D7/D10: amostra jamais entra
    // em prova). Determinismo: aritmética inteira pura + IEEE. NaN apenas quando a magnitude sai
    // do alcance de double (quociente > 2^1024) ou denominador zero — ausência honesta.
    return integer_ratio_double(value.numerator(), value.denominator());
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

/**
 * @details Combina operandos com operador duplo em ordem de avaliação fixa.
 * @return Valor combinado, ou std::nullopt quando algum operando não é avaliável.
 * @note Operando não amostrável propaga ausência, nunca elemento neutro implícito.
 */
template <typename Eval, typename Step>
std::optional<double> combine(const std::vector<Expression>& args, const Expression& var,
                              const Rational& point, Eval&& child, Step&& step) {
  auto acc = child(args.front(), var, point);
  if (!acc) return acc;
  for (std::size_t i = 1; i < args.size(); ++i) {
    const auto next = child(args[i], var, point);
    if (!next) return std::nullopt;
    acc = step(*acc, *next);
  }
  return acc;
}

/**
 * @details Avalia FnKind em double, devolvendo std::nullopt quando não avaliável.
 * @return Valor em double, ou std::nullopt para domínio, não convergência ou função fora da fatia.
 */
/**
 * @details Adaptador de `digitize_fn` para `std::optional<double>`: Value vira valor, ausência vira nullopt.
 * @param kind Função a avaliar.
 * @param arg Argumento em double.
 * @return Valor em double, ou nullopt quando não avaliável ou fora do domínio.
 */
std::optional<double> fn_double(FnKind kind, double arg) {
  // Adaptador: o roteador unico de digitizacao 1-arg e digitize_fn acima
  // (tabela stdlib + helpers especiais + checagens de dominio). Nao duplicar
  // aqui: esta versao apenas projeta Value -> optional<double>, ausencia -> nullopt.
  const FnDigitization digitized = digitize_fn(kind, arg);
  return digitized.status == FnDigitization::Status::Value
             ? std::optional<double>(digitized.value)
             : std::nullopt;
}

/**
 * @details Calcula Si(x) por série de Taylor.
 * @return Valor de Si(x), ou std::nullopt para x não finito ou não convergente.
 */

// Caminho EXATO por nó: Adição/Multiplicação reduzem via canon_rat_* (única aritmética racional do
// projeto); o que foge da trajetória demonstrável devolve nullopt em vez de aproximar.
std::optional<Rational> eval_node(const Expression& expr, const Expression& var,
                                  const Rational& point);

/**
 * @details Avalia exatamente um nó Fn de um argumento por ponto notável.
 * @return Valor racional exato, ou std::nullopt fora dos pontos notáveis.
 */
std::optional<Rational> eval_fn_exact(const Expression& expr, const Expression& var,
                                      const Rational& point) {
  if (expr.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(expr) != 1 ||
      !expr.node()->fn_payload_ref().identity.empty()) return std::nullopt;
  const auto inner = eval_node(ast_arg_at(expr, 0), var, point);
  if (!inner) return std::nullopt;
  return fn_notable_value(expr.fn_kind(), *inner);
}

/**
 * @details Avalia exatamente um nó Pow com expoente inteiro.
 * @return Potência exata, ou std::nullopt para expoente fraco ou base não exata.
 */
std::optional<Rational> eval_pow_exact(const Expression& expr, const Expression& var,
                                       const Rational& point) {
  if (ast_arg_count(expr) != 2) return std::nullopt;
  const auto base = eval_node(ast_arg_at(expr, 0), var, point);
  const auto exponent = eval_node(ast_arg_at(expr, 1), var, point);
  if (!base || !exponent) return std::nullopt;
  if (!exponent->is_integer() || !exponent->numerator().fits_long_long())
    return std::nullopt;   // expoente fraco: aproximação proibida na trajetória exata
  return exact_power(*base, exponent->numerator().to_long_long());
}

/**
 * @details Avalia exatamente um nó da árvore em var=ponto por recursão.
 * @return Valor racional exato, ou std::nullopt fora da trajetória demonstrável.
 */
std::optional<Rational> eval_node(const Expression& expr, const Expression& var,
                                  const Rational& point) {
  if (expr.is_null()) return std::nullopt;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: {
          if (ast_arg_count(expr) == 0) return std::nullopt;
          Rational total;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
            const auto value = eval_node(ast_arg_at(expr, ast_arg_i), var, point);
            if (!value) return std::nullopt;
            total = canon_rat_add(total, *value);
          }
          return total;
        }
        case AlgebraicNodeType::Mul: {
          if (ast_arg_count(expr) == 0) return std::nullopt;
          Rational product(1);
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
            const auto value = eval_node(ast_arg_at(expr, ast_arg_i), var, point);
            if (!value) return std::nullopt;
            product = canon_rat_mul(product, *value);
          }
          return product;
        }
        case AlgebraicNodeType::Pow: return eval_pow_exact(expr, var, point);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn: return eval_fn_exact(expr, var, point);
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational: return expr.rational_value();
        case NumericNodeType::Approximate: return std::nullopt;  // Numeric/Constant/formas fora: ausência honesta
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
          return same_symbol(expr, var) ? std::optional<Rational>(point) : std::nullopt;
        case AtomicNodeType::Constant: return std::nullopt;  // Numeric/Constant/formas fora: ausência honesta
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;
}

/**
 * @details Soma dois valores double.
 * @return Soma a + b.
 */
double double_sum(double a, double b) { return a + b; }
/**
 * @details Multiplica dois valores double.
 * @return Produto a * b.
 */
double double_product(double a, double b) { return a * b; }

std::optional<double> sample_node(const Expression& expr, const Expression& var,
                                  const Rational& point,
                                  const std::vector<std::pair<Expression, Rational>>* bindings = nullptr);

/**
 * @details Busca o valor vinculado de um símbolo nos bindings.
 * @return Valor racional convertido em double, ou std::nullopt quando não há binding.
 */
std::optional<double> bound_value_of(const Expression& expr,
                                     const std::vector<std::pair<Expression, Rational>>& bindings) {
  for (const auto& binding : bindings)
    if (expr_equal(expr, binding.first)) return rational_double(binding.second);
  return std::nullopt;
}

/**
 * @details Amostra um nó Fn com bindings opcionais.
 * @return Valor amostrado em double, ou std::nullopt quando não amostrável ou fora do domínio.
 */
std::optional<double> sample_fn(const Expression& expr, const Expression& var,
                                const Rational& point,
                                const std::vector<std::pair<Expression, Rational>>* bindings) {
  if (expr.type() != identity_of(FunctionalNodeType::Fn) || !expr.node()->fn_payload_ref().identity.empty()) return std::nullopt;
  if (ast_arg_count(expr) == 2) {
    const auto first = sample_node(ast_arg_at(expr, 0), var, point, bindings);
    const auto second = sample_node(ast_arg_at(expr, 1), var, point, bindings);
    if (!first || !second) return std::nullopt;
    const FnDigitization digitized = fn_double_2arg(expr.fn_kind(), *first, *second);
    return digitized.status == FnDigitization::Status::Value
               ? std::optional<double>(digitized.value)
               : std::nullopt;
  }
  if (ast_arg_count(expr) != 1) return std::nullopt;
  const auto inner = sample_node(ast_arg_at(expr, 0), var, point, bindings);
  if (!inner) return std::nullopt;
  return fn_double(expr.fn_kind(), *inner);
}

/**
 * @details Amostra um nó Pow com bindings opcionais.
 * @return Potência em double, incluindo inf/NaN como sinal de polo, ou std::nullopt quando não amostrável.
 */
std::optional<double> sample_pow(const Expression& expr, const Expression& var,
                                 const Rational& point,
                                 const std::vector<std::pair<Expression, Rational>>* bindings) {
  if (ast_arg_count(expr) != 2) return std::nullopt;
  const auto base = sample_node(ast_arg_at(expr, 0), var, point, bindings);
  const auto exponent = sample_node(ast_arg_at(expr, 1), var, point, bindings);
  if (!base || !exponent) return std::nullopt;
  return std::pow(*base, *exponent);   // inf/NaN de polos chegam como SINAL ao chamador
}

/**
 * @details Amostra um nó da árvore em var=ponto por recursão, com bindings opcionais.
 * @return Valor amostrado em double, ou std::nullopt quando não amostrável.
 */
std::optional<double> sample_node(const Expression& expr, const Expression& var,
                                  const Rational& point,
                                  const std::vector<std::pair<Expression, Rational>>* bindings) {
  if (expr.is_null()) return std::nullopt;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Approximate: return expr.numeric_payload();
        case NumericNodeType::Rational: return rational_double(expr.rational_value());
        case NumericNodeType::Complex: return std::nullopt;
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: {
          const auto args = expr.args();
          if (args.empty()) return std::nullopt;
          return combine(args, var, point,
                         [&](const Expression& arg, const Expression& v, const Rational& p) {
                           return sample_node(arg, v, p, bindings);
                         },
                         double_sum);
        }
        case AlgebraicNodeType::Mul: {
          const auto args = expr.args();
          if (args.empty()) return std::nullopt;
          return combine(args, var, point,
                         [&](const Expression& arg, const Expression& v, const Rational& p) {
                           return sample_node(arg, v, p, bindings);
                         },
                         double_product);
        }
        case AlgebraicNodeType::Pow: return sample_pow(expr, var, point, bindings);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn: return sample_fn(expr, var, point, bindings);
        case FunctionalNodeType::Lambda: return std::nullopt;
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Constant:
          /* pi/e como constantes numéricas (i é complexo: fora da amostragem double). */
          if (is_constant_named(expr, "pi")) return std::optional<double>(std::acos(-1.0));
          if (is_constant_named(expr, "e")) return std::optional<double>(std::exp(1.0));
          return std::nullopt;
        case AtomicNodeType::Symbol:
          if (same_symbol(expr, var)) return std::optional<double>(rational_double(point));
          if (bindings) return bound_value_of(expr, *bindings);
          return std::nullopt;
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // demais tipos: não amostráveis (nunca valor indeterminado)
}

}  // namespace

std::optional<double> rational_to_double(const Rational& value) {
  // [SPRINT-0/DEF-1] O caminho além-long-long entrou para AMOSTRAGEM (rational_double); a leitura
  // continua honesta: NaN = fora do alcance útil => AUSÊNCIA tipada (nullopt), nunca palpite.
  const double converted = rational_double(value);
  if (!std::isfinite(converted)) return std::nullopt;
  return converted;
}

long long effective_digits(const NumericOptions& options) {
  long long digits = options.goals.accuracy_digits.value_or(options.working_digits);
  if (digits < 1) digits = 1;
  const long long working_cap = machine_working_digits();   // binary64 -> 15 historico
  if (digits > working_cap) digits = working_cap;
  return digits;
}

std::optional<Rational> eval_exact(const Expression& expr, const Expression& var,
                                   const Rational& point) {
  return eval_node(expr, var, point);
}

std::optional<double> sample_double(const Expression& expr, const Expression& var,
                                    const Rational& point) {
  return sample_node(expr, var, point);
}

std::optional<double> sample_double_with(const Expression& expr, const Expression& var,
                                         const Rational& point,
                                         const std::vector<std::pair<Expression, Rational>>& bindings) {
  return sample_node(expr, var, point, &bindings);
}

std::optional<Expression> equation_as_function(const Expression& entry) {
  if (relation_kind_of(entry) == RelationKind::Equal) {
    if (ast_arg_count(entry) != 2) return std::nullopt;
    return make_add({ast_arg_at(entry, 0), make_mul({number(-1), ast_arg_at(entry, 1)})});
  }
  return entry.is_null() ? std::nullopt : std::optional<Expression>(entry);
}

std::vector<Identifier> free_symbol_ids(const Expression& expression) {
  // Binder-aware: parâmetros de Lambda e ligantes de cálculo NÃO contam como livres.
  return internal::free_symbols_of(expression);
}

// ===== [P1-a] Trajetória gaussiana exata em Q(i) ==========================================
namespace {

/**
 * @details Achata um valor para parte real racional, aceitando Complex com imaginação zero.
 * @return Parte real racional, ou std::nullopt quando não é literal achatável.
 */
std::optional<Rational> gauss_flat_rational_real(const Expression& value) {
  if (value.type() == identity_of(NumericNodeType::Rational)) return value.rational_value();
  if (!is_complex_number(value) || ast_arg_count(value) != 2) return std::nullopt;
  const auto im = gauss_flat_rational_real(ast_arg_at(value, 1));
  if (im && im->is_zero()) return gauss_flat_rational_real(ast_arg_at(value, 0));
  return std::nullopt;
}

/**
 * @details Reconhece recursivamente literais puros em Q(i) até profundidade máxima 8.
 * @return Valor gaussiano exato, ou std::nullopt fora de literais puros ou do teto de profundidade.
 */
std::optional<GaussianValue> gauss_lit(const Expression& value, int depth) {
  if (is_constant_named(value, "I")) return gaussian_value(Rational{}, Rational{1});
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  // Rational é testado antes do teto de profundidade, como antes; demais
  // identidades caem no fallback de Complex abaixo do switch.
  switch (value.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(value.type().subtype)) {
        case NumericNodeType::Rational:
          return gaussian_value(value.rational_value(), Rational{});
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(value.type().subtype)) {
        case AlgebraicNodeType::Add: {
          if (depth >= 8) return std::nullopt;
    if (ast_arg_count(value) == 0) return std::nullopt;
    std::optional<GaussianValue> acc;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(value); ++ast_arg_i) {
      const auto part = gauss_lit(ast_arg_at(value, ast_arg_i), depth + 1);
      if (!part) return std::nullopt;
      acc = acc ? std::optional<GaussianValue>{gaussian_add(*acc, *part)} : part;
    }
    return acc;
        }
        case AlgebraicNodeType::Mul: {
          if (depth >= 8) return std::nullopt;
          if (ast_arg_count(value) == 0) return std::nullopt;
          std::optional<GaussianValue> acc{gaussian_value(Rational{1}, Rational{})};
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(value); ++ast_arg_i) {
      const auto part = gauss_lit(ast_arg_at(value, ast_arg_i), depth + 1);
      if (!part) return std::nullopt;
      acc = gaussian_mul(*acc, *part);
    }
    return acc;
        }
        case AlgebraicNodeType::Pow: {
          if (depth >= 8) return std::nullopt;
          if (ast_arg_count(value) != 2) return std::nullopt;
    const auto base = gauss_lit(ast_arg_at(value, 0), depth + 1);
    const auto exponent = ast_arg_at(value, 1).try_rational();
    if (!base || !exponent || !exponent->is_integer()) return std::nullopt;
    const Integer& count = exponent->numerator();
    if (!count.fits_long_long()) return std::nullopt;
    const long long k = count.to_long_long();
    if (k < -4096 || k > 4096) return std::nullopt;   // mesmo teto determinístico de complex.cpp
    if (k >= 0) return gaussian_pow(*base, static_cast<unsigned long long>(k));
    const auto powered = gaussian_pow(*base, static_cast<unsigned long long>(-k));
    if (!powered) return std::nullopt;                 // base zero com expoente negativo: ausência
    return gaussian_div(gaussian_value(Rational{1}, Rational{}), *powered);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(value.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(value.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(value.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(value.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(value.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(value.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(value.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  if (depth >= 8) return std::nullopt;
  if (!is_complex_number(value) || ast_arg_count(value) != 2) return std::nullopt;
  const auto re = gauss_flat_rational_real(ast_arg_at(value, 0));
  const auto im = gauss_flat_rational_real(ast_arg_at(value, 1));
  if (!re || !im) return std::nullopt;
  return gaussian_value(*re, *im);
}

}  // namespace

std::optional<GaussianValue> eval_gauss(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;
  return gauss_lit(expression, 0);
}

std::optional<Rational> rational_of_double(double value, long long digits) {
  // Teto e caps DERIVADOS da config de precisão (binary64: |v| < 1e12, digits ≤ 15 — os
  // literais históricos saíram daqui para o ponto único docs/machine_precision.md).
  if (!std::isfinite(value) ||
      std::fabs(value) >= machine_power_of_ten(machine_working_digits() - 3))
    return std::nullopt;
  if (digits < 0) digits = 0;
  const long long working_cap = machine_working_digits();
  if (digits > working_cap) digits = working_cap;   // pedir mais seria fingir precisão
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  const double integral = std::trunc(value);
  const long long fraction = std::llround((value - integral) * std::pow(10.0, digits));
  const Integer numerator = Integer(integral) * scale + Integer(fraction);
  return Rational(numerator, scale);
}

}  // namespace num_detail

// --- corpos inline extraídos do header (declarações ficam no .hpp) ---
namespace num_detail {

// REVIEW(defect)[LIKELY]: decimal_unit(-1) (uncapped callers, e.g. OdeOptions goals in read_tolerance) -> static_cast<unsigned>(digits) becomes huge and Integer(10).pow(...) never terminates; expected digits <= 0 rejection/cap.
Rational decimal_unit(long long digits) {
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  return Rational(Integer(1), scale);
}

}  // namespace num_detail
}  // namespace symmath
