// num_detail.cpp — implementação dos helpers privados do eixo numérico. Ver num_detail.hpp.
#include "num_detail.hpp"
#include "symmath/core/machine_precision.hpp"   // tetos derivam da config única

#include <cmath>
#include <limits>
#include <vector>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"
#include "internal/fn_catalog.hpp"
#include "symmath/core/constants.hpp"   // [P1-a] is_constant_named(value, "I")

namespace symmath {
namespace num_detail {

// [R3] Si(x) por série de Taylor: Σ (−1)^k x^{2k+1}/((2k+1)(2k+1)!), recorrência de termos;
// teto de 80 termos com critério de convergência (termo < 1e-14·(1+|soma|)). nullopt =
// não-convergência ⇒ DomainError no chamador (ausência honesta, nunca valor parcial).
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

// Ei(x) = γ + ln|x| + Σ_{k>=1} x^k/(k·k!) (série convergente p/ todo x).
// x >= -12: série direta (p/ x>0 termos todos positivos, sem cancelamento;
// p/ -12<=x<0 cancelamento ainda controlado). x < -12: Ei(-z) = -E1(z) por
// fração continuada de Lentz (E1(z) = e^{-z}/z · 1/(1+1/(z+1-1/(z+2-...)))),
// precisão de máquina — a assintótica Σ k!/x^k só dá ~1% aí. x=0: singular.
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

// ζ(s) por Euler–Maclaurin: soma até N−1 + cauda assintótica com B_{2m} até m=8.
// N=20 dá erro de máquina para todo s≠1 (medido contra SymPy: ζ(2), ζ(3), ζ(1.5),
// ζ(1/2), ζ(-1/2) exatos ao ulp). A expansão é assintótica na cauda e vale pela
// continuação analítica — a série DEFINITÓRIA só converge p/ s>1, mas a fórmula
// de Euler–Maclaurin não é a série: é a função. Domínio: s finito, s≠1 (polo).
std::optional<double> zeta_euler_maclaurin(double s) {
  if (!std::isfinite(s) || s == 1.0) return std::nullopt;
  constexpr int kN = 20;
  constexpr double kBernoulli[8] = {1.0 / 6, -1.0 / 30, 1.0 / 42, -1.0 / 30,
                                    5.0 / 66, -691.0 / 2730, 7.0 / 6, -3617.0 / 510};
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
    sum += kBernoulli[m - 1] * rising / factorial *
           std::pow(static_cast<double>(kN), -s - 2.0 * m + 1.0);
  }
  return std::isfinite(sum) ? std::optional<double>(sum) : std::nullopt;
}

FnDigitization fn_double(FnKind kind, double arg) {
  if (kind == FnKind::Log && arg <= 0.0) return FnDigitization{FnDigitization::Status::DomainError};
  const double magnitude = std::fabs(arg);
  if ((kind == FnKind::ArcSin || kind == FnKind::ArcCos) && magnitude > 1.0)
    return FnDigitization{FnDigitization::Status::DomainError};
  double result = 0.0;
  switch (kind) {
    case FnKind::Sin: result = std::sin(arg); break;
    case FnKind::Cos: result = std::cos(arg); break;
    case FnKind::Tan: result = std::tan(arg); break;
    case FnKind::ArcSin: result = std::asin(arg); break;
    case FnKind::ArcCos: result = std::acos(arg); break;
    case FnKind::ArcTan: result = std::atan(arg); break;
    case FnKind::Sinh: result = std::sinh(arg); break;
    case FnKind::Cosh: result = std::cosh(arg); break;
    case FnKind::Tanh: result = std::tanh(arg); break;
    case FnKind::Exp: result = std::exp(arg); break;
    case FnKind::Log: result = std::log(arg); break;
    case FnKind::Gamma: result = std::tgamma(arg); break;   // polo em inteiros <= 0 -> inf -> DomainError
    case FnKind::Erf: result = std::erf(arg); break;
    case FnKind::Si: {
      const auto si = si_taylor(arg);
      if (!si) return FnDigitization{FnDigitization::Status::DomainError};
      result = *si;
      break;
    }
    case FnKind::Ei: {
      const auto ei = ei_series(arg);
      if (!ei) return FnDigitization{FnDigitization::Status::DomainError};
      result = *ei;
      break;
    }
    case FnKind::LambertW: {
      // W principal (ramo W_0): Newton-Raphson em f(w) = w·e^w − x, f'(w) = e^w·(w+1).
      // Domínio real: x ≥ −1/e; abaixo disso não há ramo real (DomainError, nunca NaN).
      // Chute inicial robusto: x ≥ e → log(x) − log(log(x)); caso contrário w = x.
      // Não-convergência em 100 iterações ou passo não-finito → DomainError (ausência
      // honesta, mesmo padrão do Si acima).
      if (arg < -1.0 / std::exp(1.0)) return FnDigitization{FnDigitization::Status::DomainError};
      if (arg == 0.0) return FnDigitization{FnDigitization::Status::Value, 0.0};
      double w = (arg >= std::exp(1.0)) ? std::log(arg) - std::log(std::log(arg)) : arg;
      bool converged = false;
      for (int iter = 0; iter < 100; ++iter) {
        const double ew = std::exp(w);
        const double df = ew * (w + 1.0);
        if (!std::isfinite(ew) || df == 0.0) return FnDigitization{FnDigitization::Status::DomainError};
        const double w_new = w - (w * ew - arg) / df;
        if (!std::isfinite(w_new)) return FnDigitization{FnDigitization::Status::DomainError};
        w = w_new;
        /* Critério em w, não em residual: erro ≈ residual/|f′(w)|. Perto da
         * ramificação f′(w)=e^w(w+1) → 0 e residual pequeno NÃO limita o erro
         * em w (o critério antigo publicava w errado com confiança). */
        const double ew2 = std::exp(w);
        const double df2 = ew2 * (w + 1.0);
        if (std::isfinite(ew2) && df2 != 0.0 &&
            std::fabs(w * ew2 - arg) / std::fabs(df2) <= 1e-13 * std::max(1.0, std::fabs(w))) {
          converged = true;
          break;
        }
      }
      if (!converged) return FnDigitization{FnDigitization::Status::DomainError};
      result = w;
      break;
    }
    case FnKind::LambertWm1: {
      // W_−1 (segundo ramo real): Newton-Raphson em f(w) = w·e^w − x com a
      // salvaguarda w < −1 (iterada que cruza −1 volta para (w−1)/2). Domínio
      // real [−1/e, 0); fora dele DomainError (nunca NaN). Chute: log(−x), refinado
      // por log(−x) − log(−log(−x)) para x > −0.1.
      const double minus_inv_e = -1.0 / std::exp(1.0);
      if (arg < minus_inv_e || arg >= 0.0) return FnDigitization{FnDigitization::Status::DomainError};
      if (arg == minus_inv_e) return FnDigitization{FnDigitization::Status::Value, -1.0};
      double w = std::log(-arg);
      if (arg > -0.1) w = std::log(-arg) - std::log(-std::log(-arg));
      bool converged = false;
      for (int iter = 0; iter < 100; ++iter) {
        const double ew = std::exp(w);
        const double df = ew * (w + 1.0);
        if (!std::isfinite(ew) || df == 0.0) return FnDigitization{FnDigitization::Status::DomainError};
        double w_new = w - (w * ew - arg) / df;
        if (!std::isfinite(w_new)) return FnDigitization{FnDigitization::Status::DomainError};
        if (w_new > -1.0) w_new = (w - 1.0) / 2.0;   // salvaguarda: ramo é (−∞, −1)
        w = w_new;
        /* Critério em w, não em residual: erro ≈ residual/|f′(w)| (mesma
         * correção do ramo principal — perto da ramificação f′ → 0). */
        const double ew2 = std::exp(w);
        const double df2 = ew2 * (w + 1.0);
        if (std::isfinite(ew2) && df2 != 0.0 &&
            std::fabs(w * ew2 - arg) / std::fabs(df2) <= 1e-13 * std::max(1.0, std::fabs(w))) {
          converged = true;
          break;
        }
      }
      if (!converged) return FnDigitization{FnDigitization::Status::DomainError};
      result = w;
      break;
    }
    case FnKind::Floor: result = std::floor(arg); break;
    case FnKind::Sign: result = arg > 0.0 ? 1.0 : arg < 0.0 ? -1.0 : 0.0; break;
    case FnKind::Zeta: {
      // Zeros triviais: ζ(-2m) = 0 exatamente (equação funcional: seno se anula).
      if (arg < 0.0 && arg == std::floor(arg) && std::fmod(arg, 2.0) == 0.0) {
        result = 0.0;
        break;
      }
      if (arg < 0.0) {
        // s<0 via REFLEXÃO (DLMF 25.2.2): a EM é assintótica e cancela
        // catastróficamente para s<<0 (medido: ζ(-9) errava 2.3e-3 com bound
        // 7e-15; ζ(-31) dava 1.4e27 vs 4.7e8). A reflexão move para 1-s>1,
        // onde a EM é precisa. Γ(1-s) estoura p/ s<-170 ⇒ ausência honesta.
        const double t = 1.0 - arg;
        const auto zeta_t = zeta_euler_maclaurin(t);
        const double gamma_t = std::tgamma(t);
        if (!zeta_t || !std::isfinite(gamma_t)) return FnDigitization{FnDigitization::Status::DomainError};
        const double reflected = std::pow(2.0, arg) * std::pow(M_PI, arg - 1.0) *
                                 std::sin(M_PI * arg / 2.0) * gamma_t * *zeta_t;
        if (!std::isfinite(reflected)) return FnDigitization{FnDigitization::Status::DomainError};
        result = reflected;
        break;
      }
      const auto value = zeta_euler_maclaurin(arg);
      if (!value) return FnDigitization{FnDigitization::Status::DomainError};
      result = *value;
      break;
    }
    case FnKind::HarmonicNumber: {
      // H(n) = Σ_{k=1}^n 1/k para inteiro n em [0, 10^6] (soma direta);
      // fracionário x >= 0 via H(x) = ψ(x+1) + γ = ψ(x+1) − ψ(1) (digamma_real).
      if (!std::isfinite(arg) || arg < 0.0) return FnDigitization{FnDigitization::Status::DomainError};
      if (arg == std::floor(arg)) {
        if (arg > 1000000.0) return FnDigitization{FnDigitization::Status::DomainError};
        double harmonic = 0.0;
        for (long long k = 1; k <= static_cast<long long>(arg); ++k) harmonic += 1.0 / k;
        result = harmonic;
        break;
      }
      const auto psi_next = digamma_real(arg + 1.0);
      const auto psi_one = digamma_real(1.0);
      if (!psi_next || !psi_one || !std::isfinite(*psi_next - *psi_one))
        return FnDigitization{FnDigitization::Status::DomainError};
      result = *psi_next - *psi_one;
      break;
    }
    default: return FnDigitization{FnDigitization::Status::Unsupported};
  }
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

// Raiz n-ésima inteira EXATA de um inteiro (n >= 2): busca binária na magnitude com teto
// 2^(bitlen/n + 1); o candidato é confirmado elevando-o de volta (proof-by-reconstruction —
// nenhuma estimativa flutuante entra). Base negativa só tem raiz real em índice ÍMPAR.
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

// ζ'(s) pela DERIVADA da Euler–Maclaurin (não diferença finita): derivar cada
// termo de zeta_euler_maclaurin. O termo do polo usa a separação 1/h + expm1(-h·L)/h
// (L=ln N); a derivada de expm1(-hL)/h usa série de Taylor p/ |h|<0.01 (estável).
std::optional<double> zeta_prime_euler_maclaurin(double s) {
  if (!std::isfinite(s) || s == 1.0) return std::nullopt;
  constexpr int kN = 20;
  constexpr double kBernoulli[8] = {1.0 / 6, -1.0 / 30, 1.0 / 42, -1.0 / 30,
                                    5.0 / 66, -691.0 / 2730, 7.0 / 6, -3617.0 / 510};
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
    result += kBernoulli[m - 1] / factorial * std::pow(static_cast<double>(kN), -s - 2.0 * m + 1.0) *
              (rising_deriv - rising * log_n);
  }
  return std::isfinite(result) ? std::optional<double>(result) : std::nullopt;
}

// ψ(z) = Γ′(z)/Γ(z) p/ z>0 real: recorrência ψ(z+1)=ψ(z)+1/z até z>=8 e
// assintótica ψ(z) ~ ln z − 1/(2z) − Σ_{m=1}^{8} B_{2m}/(2m·z^{2m}).
std::optional<double> digamma_positive(double z) {
  if (!std::isfinite(z) || z <= 0.0) return std::nullopt;
  constexpr double kBernoulli[8] = {1.0 / 6, -1.0 / 30, 1.0 / 42, -1.0 / 30,
                                    5.0 / 66, -691.0 / 2730, 7.0 / 6, -3617.0 / 510};
  double shift = 0.0;
  while (z < 8.0) { shift += 1.0 / z; z += 1.0; }
  double value = std::log(z) - 1.0 / (2.0 * z);
  double power = 1.0 / (z * z);
  for (int m = 1; m <= 8; ++m) {
    value -= kBernoulli[m - 1] / (2.0 * m) * power;
    power /= (z * z);
  }
  return std::isfinite(value) ? std::optional<double>(value - shift) : std::nullopt;
}

std::optional<double> digamma_real(double z) {
  if (!std::isfinite(z) || (z == std::floor(z) && z <= 0.0)) return std::nullopt;  // polo de Γ
  if (z > 0.0) return digamma_positive(z);
  // z<0 não-polo: sobe por recorrência ψ(z) = ψ(z+n) − Σ_{k=0}^{n−1} 1/(z+k) até z+n>0.
  double shift = 0.0;
  while (z <= 0.0) { shift += 1.0 / z; z += 1.0; }
  const auto value = digamma_positive(z);
  return value ? std::optional<double>(*value - shift) : std::nullopt;
}

std::optional<double> trigamma_real(double z) {
  if (!std::isfinite(z) || (z == std::floor(z) && z <= 0.0)) return std::nullopt;  // polo de Γ
  double shift = 0.0;
  while (z <= 0.0) { shift += 1.0 / (z * z); z += 1.0; }  // ψ₁(z) = ψ₁(z+1) + 1/z²
  while (z < 8.0) { shift += 1.0 / (z * z); z += 1.0; }
  // assintótica: 1/z + 1/(2z²) + Σ B_{2m}/z^{2m+1} (B₂=1/6, B₄=-1/30, B₆=1/42, ...)
  constexpr double kBernoulli[6] = {1.0 / 6, -1.0 / 30, 1.0 / 42, -1.0 / 30,
                                    5.0 / 66, -691.0 / 2730};
  double value = 1.0 / z + 1.0 / (2.0 * z * z);
  double power = 1.0 / (z * z * z);  // 1/z³
  for (int m = 0; m < 6; ++m) {
    value += kBernoulli[m] * power;
    power /= (z * z);
  }
  return std::isfinite(value) ? std::optional<double>(value + shift) : std::nullopt;
}

// ζ′(s) p/ s<0 via REFLEXÃO (DLMF 25.2.2): ζ(s) = 2^s π^{s-1} sin(πs/2) Γ(1-s) ζ(1-s).
// Zeros triviais (s=-2n) usam a fórmula fechada (-1)^n (2n)!/(2(2π)^{2n})·ζ(2n+1);
// demais s<0 derivam o log: ζ′/ζ = ln2+lnπ+(π/2)cot(πs/2)−ψ(1-s)+ζ′(1-s)/ζ(1-s),
// com 1-s>1 na EM (precisa). A EM derivada direta em s<0 cancela ~1e5:1 (medido).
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
    return coeff * std::pow(M_PI, -2.0 * n) * *zeta_odd;
  }
  const auto zeta_t = zeta_euler_maclaurin(t);
  const auto zeta_prime_t = zeta_prime_euler_maclaurin(t);
  const auto psi_t = digamma_positive(t);
  if (!zeta_t || !zeta_prime_t || !psi_t || *zeta_t == 0.0) return std::nullopt;
  const double zeta_s = std::pow(2.0, s) * std::pow(M_PI, s - 1.0) *
                        std::sin(M_PI * s / 2.0) * std::tgamma(t) * *zeta_t;
  const double log_deriv = std::log(2.0) + std::log(M_PI) +
                           (M_PI / 2.0) / std::tan(M_PI * s / 2.0) - *psi_t -
                           *zeta_prime_t / *zeta_t;
  return std::isfinite(zeta_s * log_deriv) ? std::optional<double>(zeta_s * log_deriv)
                                            : std::nullopt;
}

// ζ″(s) pela 2ª DERIVADA da Euler–Maclaurin (s >= 0): derivar cada termo de
// zeta_prime_euler_maclaurin. O termo do polo usa 2/h³ + g″(h), g = expm1(-hL)/h;
// a 2ª derivada do fatorial crescente usa somas excluindo 1 e 2 fatores.
// N=60/M=12 (medido): o truncamento assintótico limita a ~1e-8 em s<1 e
// ~1e-11 em s>=2 — o chamador publica piso de truncamento ESTIMADO (não 64·eps).
std::optional<double> zeta_double_prime_euler_maclaurin(double s) {
  if (!std::isfinite(s) || s == 1.0) return std::nullopt;
  constexpr int kN = 60;
  constexpr double kBernoulli[12] = {1.0 / 6, -1.0 / 30, 1.0 / 42, -1.0 / 30, 5.0 / 66,
                                     -691.0 / 2730, 7.0 / 6, -3617.0 / 510, -43867.0 / 798,
                                     174611.0 / 330, 854513.0 / 138, -236364091.0 / 2730};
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
    result += kBernoulli[m - 1] / factorial * std::pow(static_cast<double>(kN), -s - 2.0 * m + 1.0) *
              (rising_second - 2.0 * rising_deriv * log_n + rising * log_n * log_n);
  }
  return std::isfinite(result) ? std::optional<double>(result) : std::nullopt;
}

// ζ″(s) p/ s<0 via REFLEXÃO 2ª derivada: ζ = F·ζ(1-s), F = 2^s π^{s-1} sin(πs/2) Γ(1-s).
// ζ″ = ζ·[L² + L′ − 2L·(ζ′(t)/ζ(t)) + ζ″(t)/ζ(t)], t = 1−s, com L = F′/F e
// L′ = −(π/2)²csc²(πs/2) + ψ′(t). Zeros triviais s=−2n: forma fechada
// (−1)^n (2n)!/(2^{2n} π^{2n})·ζ(2n+1)·[ln(2π) − ψ(2n+1) − ζ′(2n+1)/ζ(2n+1)].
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
    const double coeff = ((n % 2 == 1) ? -1.0 : 1.0) * factorial / (two_pow * std::pow(M_PI, 2.0 * n));
    const double bracket = std::log(2.0 * M_PI) - *psi_odd - *zeta_prime_odd / *zeta_odd;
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
  const double zeta_s = std::pow(2.0, s) * std::pow(M_PI, s - 1.0) *
                        std::sin(M_PI * s / 2.0) * std::tgamma(t) * *zeta_t;
  const double half_pi = M_PI / 2.0;
  const double L = std::log(2.0) + std::log(M_PI) + half_pi / std::tan(half_pi * s) - *psi_t;
  const double Lp = -half_pi * half_pi / (std::sin(half_pi * s) * std::sin(half_pi * s)) + *tri_t;
  const double value = zeta_s * (L * L + Lp - 2.0 * L * (*zeta_prime_t / *zeta_t) +
                                 *zeta_pp_t / *zeta_t);
  return std::isfinite(value) ? std::optional<double>(value) : std::nullopt;
}

FnDigitization fn_double_2arg(FnKind kind, double a, double b) {
  switch (kind) {
    case FnKind::ZetaDeriv: {
      // k=1: EM derivada (s>=0) / reflexão (s<0). k=2: EM 2ª derivada (s>=0) /
      // reflexão 2ª derivada + forma fechada nos zeros triviais (s<0). k>=3 fora.
      if (std::floor(a) != a) return FnDigitization{FnDigitization::Status::Unsupported};
      std::optional<double> value;
      if (a == 1.0) value = b < 0.0 ? zeta_prime_reflected(b) : zeta_prime_euler_maclaurin(b);
      else if (a == 2.0)
        value = b < 0.0 ? zeta_double_prime_reflected(b) : zeta_double_prime_euler_maclaurin(b);
      else return FnDigitization{FnDigitization::Status::Unsupported};
      if (!value) return FnDigitization{FnDigitization::Status::DomainError};
      return FnDigitization{FnDigitization::Status::Value, *value};
    }
    case FnKind::Beta: {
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
    case FnKind::Binomial: {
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
    case FnKind::PolyGamma: {
      // Só ordem 0 (digamma ψ(z)); ordens >= 1 fora da fatia.
      if (a != 0.0 || std::floor(a) != a || !std::isfinite(b))
        return FnDigitization{FnDigitization::Status::Unsupported};
      const auto value = digamma_real(b);
      if (!value) return FnDigitization{FnDigitization::Status::DomainError};  // polo de Γ
      return FnDigitization{FnDigitization::Status::Value, *value};
    }
    default: return FnDigitization{FnDigitization::Status::Unsupported};
  }
}


namespace {

bool same_var(const Expression& node, const Expression& var) {
  // var nula é CONVENÇÃO estabelecida: "sem variável a amostrar" (objective_at amostra
  // pós-substituição). Nenhum símbolo casa com var nula — guarda antes de type() (a guarda
  // de Expression::type() trapa em nulo; a suposição de não-nulo era latente aqui).
  if (var.is_null() || node.is_null()) return false;
  return var.type() == NodeType::Symbol && node.type() == NodeType::Symbol &&
         node.symbol_identity() == var.symbol_identity();
}

// [SPRINT-0/DEF-1] num/den -> double SEM teto long long (consumido por rational_double/rational_
// to_double quando os componentes estouram long long — ex.: bordas digitizadas 10^15 subdivididas
// pela bisseção de Simpson). Parte inteira exata via divmod de Integer; fração por expansão
// binária truncada em 60 passos determinísticos (cada passo dobra o resto e compara com o
// denominador — sem segunda verdade aritmética, tudo pela infra Integer canônica).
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
  // fração do quociente escalonado: remainder/b em [0,1) — mesmo laço de 60 passos;
  // o expoente é aplicado ao final sobre (quociente + fração).
  const double fraction_scale = std::ldexp(1.0, -scale_exp);
  Integer rest = remainder;
  const Integer two(2);
  double scale = 0.5;
  for (int step = 0; step < 60 && !rest.is_zero(); ++step) {
    rest = rest * two;
    if (!(rest < b)) {
      rest = rest - b;
      accumulated += scale;
    }
    scale *= 0.5;
  }
  return negative ? -accumulated : accumulated;
}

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

// Combina todos os operandos com um operador duplo determinístico (ordem de avaliação fixa).
// Operando NÃO amostrável propaga AUSÊNCIA (nullopt): descartá-lo em silêncio transformaria
// parâmetros simbólicos em elemento neutro — exatamente o "palpite" que o contrato do módulo
// proíbe (find_minimum(x²−b·x) reportava −1/4 como se b=1).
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

std::optional<double> si_series(double x);   // definido abaixo (série de Taylor de Si)

std::optional<double> fn_double(FnKind kind, double arg) {
  switch (kind) {
    case FnKind::Sin: return std::sin(arg);
    case FnKind::Cos: return std::cos(arg);
    case FnKind::Tan: return std::tan(arg);
    case FnKind::ArcSin: return std::asin(arg);
    case FnKind::ArcCos: return std::acos(arg);
    case FnKind::ArcTan: return std::atan(arg);
    case FnKind::Sinh: return std::sinh(arg);
    case FnKind::Cosh: return std::cosh(arg);
    case FnKind::Tanh: return std::tanh(arg);
    case FnKind::Exp: return std::exp(arg);
    case FnKind::Log: return arg > 0.0 ? std::optional<double>(std::log(arg)) : std::nullopt;
    case FnKind::Gamma: return std::tgamma(arg);
    case FnKind::Abs: return std::fabs(arg);
    case FnKind::Sign: return arg > 0.0 ? std::optional<double>(1.0)
                              : arg < 0.0 ? std::optional<double>(-1.0)
                                          : std::optional<double>(0.0);
    case FnKind::Erf: return std::erf(arg);
    case FnKind::Floor: return std::floor(arg);
    case FnKind::Si: return si_series(arg);
    case FnKind::Ei: return ei_series(arg);
    case FnKind::Zeta: return zeta_euler_maclaurin(arg);
    case FnKind::HarmonicNumber: {
      if (!std::isfinite(arg) || arg < 0.0) return std::nullopt;
      if (arg == std::floor(arg)) {
        if (arg > 1000000.0) return std::nullopt;
        double harmonic = 0.0;
        for (long long k = 1; k <= static_cast<long long>(arg); ++k) harmonic += 1.0 / k;
        return harmonic;
      }
      const auto psi_next = digamma_real(arg + 1.0);
      const auto psi_one = digamma_real(1.0);
      if (!psi_next || !psi_one) return std::nullopt;
      return std::isfinite(*psi_next - *psi_one) ? std::optional<double>(*psi_next - *psi_one)
                                                 : std::nullopt;
    }
    default: return std::nullopt;   // Ei/PolyGamma: sem avaliação numérica nesta fatia
  }
}

// Si(x) = Σ_{k=0}^∞ (−1)^k · x^{2k+1} / ((2k+1)·(2k+1)!): t_{k+1} = −t_k·x²·(2k+1)/((2k+2)(2k+3)²)
// (mesma recorrência corrigida de si_taylor). Convergente para todo x; teto de 120 termos.
std::optional<double> si_series(double x) {
  if (!std::isfinite(x)) return std::nullopt;
  double term = x;   // k = 0: x/(1·1!)
  double sum = term;
  for (int k = 0; k < 120; ++k) {
    const double kk = static_cast<double>(k);
    term = -term * (x * x) * (2.0 * kk + 1.0) / ((2.0 * kk + 2.0) * (2.0 * kk + 3.0) * (2.0 * kk + 3.0));
    sum += term;
    if (std::fabs(term) < 1e-15 * (1.0 + std::fabs(sum))) return sum;
  }
  return std::nullopt;
}

// Caminho EXATO por nó: Adição/Multiplicação reduzem via canon_rat_* (única aritmética racional do
// projeto); o que foge da trajetória demonstrável devolve nullopt em vez de aproximar.
std::optional<Rational> eval_node(const Expression& expr, const Expression& var,
                                  const Rational& point);

std::optional<Rational> eval_fn_exact(const Expression& expr, const Expression& var,
                                      const Rational& point) {
  if (expr.type() != NodeType::Fn || ast_arg_count(expr) != 1 ||
      !expr.node()->fn_payload.identity.empty()) return std::nullopt;
  const auto inner = eval_node(ast_arg_at(expr, 0), var, point);
  if (!inner) return std::nullopt;
  return fn_notable_value(expr.fn_kind(), *inner);
}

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

std::optional<Rational> eval_node(const Expression& expr, const Expression& var,
                                  const Rational& point) {
  if (expr.is_null()) return std::nullopt;
  switch (expr.type()) {
    case NodeType::Add: {
      if (ast_arg_count(expr) == 0) return std::nullopt;
      Rational total;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
        const auto value = eval_node(ast_arg_at(expr, ast_arg_i), var, point);
        if (!value) return std::nullopt;
        total = canon_rat_add(total, *value);
      }
      return total;
    }
    case NodeType::Mul: {
      if (ast_arg_count(expr) == 0) return std::nullopt;
      Rational product(1);
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
        const auto value = eval_node(ast_arg_at(expr, ast_arg_i), var, point);
        if (!value) return std::nullopt;
        product = canon_rat_mul(product, *value);
      }
      return product;
    }
    case NodeType::Pow: return eval_pow_exact(expr, var, point);
    case NodeType::Fn: return eval_fn_exact(expr, var, point);
    case NodeType::Rational: return expr.rational_value();
    case NodeType::Symbol:
      return same_var(expr, var) ? std::optional<Rational>(point) : std::nullopt;
    default: return std::nullopt;   // Numeric/Constant/formas fora: ausência honesta
  }
}

double double_sum(double a, double b) { return a + b; }
double double_product(double a, double b) { return a * b; }

std::optional<double> sample_node(const Expression& expr, const Expression& var,
                                  const Rational& point,
                                  const std::vector<std::pair<Expression, Rational>>* bindings = nullptr);

/* [SPRINT-2/L2] Símbolos parcialmente vinculados: na integração ITERADA as coordenadas externas já
 * amostradas resolvem símbolos do integrando (x·y com y=no painel: x vem das bindings). Mesma
 * trajetória de sample_node — nada novo de aritmética — só a folha Symbol consulta bindings quando
 * não é a variável corrente. Sem bindings o comportamento é BYTE-A-BYTE idêntico ao vigente
 * (símbolo livre ⇒ nullopt, ausência honesta preservada para as faces antigas). */
std::optional<double> bound_value_of(const Expression& expr,
                                     const std::vector<std::pair<Expression, Rational>>& bindings) {
  for (const auto& binding : bindings)
    if (expr_equal(expr, binding.first)) return rational_double(binding.second);
  return std::nullopt;
}

std::optional<double> sample_fn(const Expression& expr, const Expression& var,
                                const Rational& point,
                                const std::vector<std::pair<Expression, Rational>>* bindings) {
  if (expr.type() != NodeType::Fn || !expr.node()->fn_payload.identity.empty()) return std::nullopt;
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

std::optional<double> sample_pow(const Expression& expr, const Expression& var,
                                 const Rational& point,
                                 const std::vector<std::pair<Expression, Rational>>* bindings) {
  if (ast_arg_count(expr) != 2) return std::nullopt;
  const auto base = sample_node(ast_arg_at(expr, 0), var, point, bindings);
  const auto exponent = sample_node(ast_arg_at(expr, 1), var, point, bindings);
  if (!base || !exponent) return std::nullopt;
  return std::pow(*base, *exponent);   // inf/NaN de polos chegam como SINAL ao chamador
}

std::optional<double> sample_node(const Expression& expr, const Expression& var,
                                  const Rational& point,
                                  const std::vector<std::pair<Expression, Rational>>* bindings) {
  if (expr.is_null()) return std::nullopt;
  switch (expr.type()) {
    case NodeType::Numeric: return expr.numeric_payload();
    case NodeType::Add: {
      const auto args = expr.args();
      if (args.empty()) return std::nullopt;
      return combine(args, var, point,
                     [&](const Expression& arg, const Expression& v, const Rational& p) {
                       return sample_node(arg, v, p, bindings);
                     },
                     double_sum);
    }
    case NodeType::Mul: {
      const auto args = expr.args();
      if (args.empty()) return std::nullopt;
      return combine(args, var, point,
                     [&](const Expression& arg, const Expression& v, const Rational& p) {
                       return sample_node(arg, v, p, bindings);
                     },
                     double_product);
    }
    case NodeType::Pow: return sample_pow(expr, var, point, bindings);
    case NodeType::Fn: return sample_fn(expr, var, point, bindings);
    case NodeType::Rational: return rational_double(expr.rational_value());
    case NodeType::Constant:
      /* pi/e como constantes numéricas (i é complexo: fora da amostragem double). */
      if (is_constant_named(expr, "pi")) return std::optional<double>(std::acos(-1.0));
      if (is_constant_named(expr, "e")) return std::optional<double>(std::exp(1.0));
      return std::nullopt;
    case NodeType::Symbol:
      if (same_var(expr, var)) return std::optional<double>(rational_double(point));
      if (bindings) return bound_value_of(expr, *bindings);
      return std::nullopt;
    default: return std::nullopt;
  }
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
  if (entry.type() == NodeType::Fn && entry.fn_kind() == FnKind::EvEqual) {
    if (ast_arg_count(entry) != 2) return std::nullopt;
    return make_add({ast_arg_at(entry, 0), make_mul({number(-1), ast_arg_at(entry, 1)})});
  }
  return entry.is_null() ? std::nullopt : std::optional<Expression>(entry);
}

namespace {
void collect_symbols(const Expression& expr, std::vector<Identifier>& out) {
  if (expr.is_null()) return;
  if (expr.type() == NodeType::Symbol) {
    const Identifier id = expr.symbol_identity();
    for (const Identifier& seen : out)
      if (seen == id) return;   // dedupe por identidade (não por texto: ver finding F11)
    out.push_back(id);
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    const Expression child = ast_arg_at(expr, ast_arg_i);
    collect_symbols(child, out);
  }
}
}  // namespace

std::vector<Identifier> free_symbol_ids(const Expression& expression) {
  std::vector<Identifier> ids;
  collect_symbols(expression, ids);
  return ids;
}

// ===== [P1-a] Trajetória gaussiana exata em Q(i) ==========================================
namespace {

// Parte real achatada: átomo racional OU Complex com im literal zero (coerção REP01/CMP07 —
// mesma política do flat_real de algebra/complex.cpp; a ARITMÉTICA não é duplicada aqui,
// só o reconhecimento léxico de LITERAIS puros).
std::optional<Rational> gauss_flat_real(const Expression& value) {
  if (value.type() == NodeType::Rational) return value.rational_value();
  if (!is_complex_number(value) || ast_arg_count(value) != 2) return std::nullopt;
  const auto im = gauss_flat_real(ast_arg_at(value, 1));
  if (im && im->is_zero()) return gauss_flat_real(ast_arg_at(value, 0));
  return std::nullopt;
}

// Reconhecimento recursivo de literais puros em Q(i), profundidade máxima 8 (espelha
// lit_of_depth de complex.cpp: determinismo e orçamento estrutural idênticos).
std::optional<GaussianValue> gauss_lit(const Expression& value, int depth) {
  if (is_constant_named(value, "I")) return gaussian_value(Rational{}, Rational{1});
  if (value.type() == NodeType::Rational)
    return gaussian_value(value.rational_value(), Rational{});
  if (depth >= 8) return std::nullopt;
  if (value.type() == NodeType::Add) {
    if (ast_arg_count(value) == 0) return std::nullopt;
    std::optional<GaussianValue> acc;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(value); ++ast_arg_i) {
      const auto part = gauss_lit(ast_arg_at(value, ast_arg_i), depth + 1);
      if (!part) return std::nullopt;
      acc = acc ? std::optional<GaussianValue>{gaussian_add(*acc, *part)} : part;
    }
    return acc;
  }
  if (value.type() == NodeType::Mul) {
    if (ast_arg_count(value) == 0) return std::nullopt;
    std::optional<GaussianValue> acc{gaussian_value(Rational{1}, Rational{})};
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(value); ++ast_arg_i) {
      const auto part = gauss_lit(ast_arg_at(value, ast_arg_i), depth + 1);
      if (!part) return std::nullopt;
      acc = gaussian_mul(*acc, *part);
    }
    return acc;
  }
  if (value.type() == NodeType::Pow) {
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
  if (!is_complex_number(value) || ast_arg_count(value) != 2) return std::nullopt;
  const auto re = gauss_flat_real(ast_arg_at(value, 0));
  const auto im = gauss_flat_real(ast_arg_at(value, 1));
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

Rational decimal_unit(long long digits) {
  const Integer scale = Integer(10).pow(static_cast<unsigned>(digits));
  return Rational(Integer(1), scale);
}

}  // namespace num_detail
}  // namespace symmath
