// transcendent.cpp — DIGITIZAÇÃO de pi/e com aritmética EXATA de inteiros e cota honesta.
// Ver include/symmath/numeric/transcendent.hpp para o contrato amarrado (pins: td01..td09).
//
// Trajetória (mesma disciplina do examples/transcendent_digits.cpp, agora DENTRO da lib):
//   pi = 16·arctan(1/5) − 4·arctan(1/239)   (Machin, 1706); séries alternantes de Leibniz:
//        truncagem tem erro < primeiro termo NÃO somado ⇒ cota RIGOROSA de truncamento;
//   e  = soma_k 1/k!                        resto majorado pela geométrica de razão ≤ 1/(k+2):
//        rest < u·(m+2)/(m+1), u = primeiro termo omitido ⇒ cota RIGOROSA também;
// A referência é calculada em Fraction (Integer arbitrário) com H = decimal_digits(config)+8 casas
// — a margem de 8 é guarda da casa (mesmo espírito do fator conservativo 2 do memory budget), não
// política de precisão: a política vem SEMPRE de machine_precision() (docs/machine_precision.md).
// O double publicado é o ARREDONDAMENTO binário correto da referência (round-nearest construído
// por divisão inteira exata + ldexp — determinístico entre plataformas IEEE). Erro de
// representação é MEDIDO como |double − referência| em Q exato; achieved_error = trunc+rep contém
// o erro real por construção: |d − π| ≤ |d − ref| + |ref − π|.
#include "internal/ast_args.hpp"
#include "symmath/numeric/transcendent.hpp"

#include "numeric/num_detail.hpp"              // fn_double: digitização double única (com n_evaluate)
#include "symmath/algebra/simplify.hpp"        // full_simplify: expoente do parser
#include "symmath/core/constants.hpp"          // is_constant_named(pi()/euler())
#include "symmath/core/machine_precision.hpp"  // config única de precisão (consultada, nunca hardcoded)

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>
#include <limits>

namespace symmath {

const char* transcendent_refusal_name(TranscendentRefusal refusal) {
  switch (refusal) {
    case TranscendentRefusal::ComposedDeferred: return "composed_transcendent_deferred";
    case TranscendentRefusal::InvalidDigitsRequest: return "digits_invalid_request";
  }
  return "?";
}

const char* numv_refusal_name(NumvRefusal refusal) {
  switch (refusal) {
    case NumvRefusal::SymbolNotBound: return "symbol_not_bound";
    case NumvRefusal::DivisionByZero: return "division_by_zero";
    case NumvRefusal::DenominatorNearZero: return "denominator_near_zero";
    case NumvRefusal::FunctionOutsideRoute: return "function_outside_route";
    case NumvRefusal::NonIntegerExponent: return "non_integer_exponent";
    case NumvRefusal::ExponentBeyondCap: return "exponent_beyond_recursive_cap";
    case NumvRefusal::BindingCycle: return "binding_cycle";
    case NumvRefusal::MagnitudeOutsideDouble: return "magnitude_outside_double";
    case NumvRefusal::InvalidDigitsRequest: return "digits_invalid_request";
    case NumvRefusal::UnsupportedForm: return "unsupported_form";
  }
  return "?";
}

namespace {

// Fração p/q com q > 0 sempre normalizado (gcd aplicado; sinal mora no numerador).
struct Frac {
  Integer num{0};
  Integer den{1};
};

/**
 * @details Normaliza uma fração p/q com denominador positivo, reduzindo pelo gcd.
 * @return Frac normalizada, com o sinal no numerador.
 */
Frac make_frac(Integer num, Integer den) {
  if (den.is_negative()) { num = -num; den = -den; }
  const Integer g = igcd(num.abs(), den);   // gcd(0,x)=x; denominadores nunca são zero aqui
  if (!g.is_zero()) { num = num / g; den = den / g; }
  return Frac{num, den};
}

Frac frac_of(long long value) { return Frac{Integer(value), Integer(1)}; }

/**
 * @details Soma duas frações normalizadas.
 * @return Soma normalizada a + b.
 */
Frac fadd(const Frac& a, const Frac& b) {
  return make_frac(a.num * b.den + b.num * a.den, a.den * b.den);
}

/**
 * @details Subtrai duas frações normalizadas.
 * @return Diferença normalizada a - b.
 */
Frac fsub(const Frac& a, const Frac& b) {
  return make_frac(a.num * b.den - b.num * a.den, a.den * b.den);
}

/**
 * @details Multiplica duas frações normalizadas.
 * @return Produto normalizado a * b.
 */
Frac fmul(const Frac& a, const Frac& b) {
  return make_frac(a.num * b.num, a.den * b.den);
}

/**
 * @details Calcula 2 elevado a exponent como Integer.
 * @return Potência de dois correspondente.
 */
Integer pow2(int exponent) { return Integer(2).pow(static_cast<unsigned>(exponent)); }

/**
 * @details Converte Integer em double cortando bits altos e somando o resíduo escalado.
 * @return Aproximação double do inteiro, suficiente para cotas de erro.
 * @note Não publica dígitos do valor.
 */
double int_to_double(const Integer& v) {
  if (v.is_zero()) return 0.0;
  const bool negative = v.is_negative();
  const Integer magnitude = v.abs();
  const int bits = magnitude.bit_length();
  if (bits <= 53) {
    const double result = static_cast<double>(magnitude.to_long_long());
    return negative ? -result : result;
  }
  const int shift = bits - 53;
  const Integer top = magnitude / pow2(shift);            // < 2^53: conversão exacta
  const Integer rest = magnitude % pow2(shift);
  const double high = std::ldexp(static_cast<double>(top.to_long_long()), shift);
  /* resíduo recursivo: rest < magnitude mas pode ter MAIS de 63 bits (shift grande) — a própria
   * decomposição binária o resolve; ldexp(1,shift) estoura p/ shift > 1023 ⇒ low vira 0,Contribuição
   * abaixo de qualquer ulp publicável (caminho só reporta cotas). */
  const double low = int_to_double(rest) / std::ldexp(1.0, shift);
  const double result = high + low;
  return negative ? -result : result;
}

/**
 * @details Converte a fração num/den em double pela divisão dos inteiros convertidos.
 * @return Valor double da fração, ou 0.0 quando num é zero.
 */
double frac_to_double(const Integer& num, const Integer& den) {
  if (num.is_zero()) return 0.0;
  return int_to_double(num) / int_to_double(den);
}

/**
 * @details Converte uma Frac em double delegando à versão num/den.
 * @return Valor double da fração.
 */
double frac_to_double(const Frac& f) { return frac_to_double(f.num, f.den); }

/**
 * @details Calcula arctan(1/x) truncado na escala dada pela série de Leibniz.
 * @return Par soma truncada e primeiro termo não somado, com erro menor que o termo omitido.
 */
std::pair<Frac, Frac> arctan_inverse(long long x, unsigned scale) {
  const Integer ten_scale = Integer(10).pow(scale);
  const Integer base(x);
  Frac sum = frac_of(0);
  for (unsigned k = 0;; ++k) {
    const Integer xp = base.pow(2 * k + 1);
    const Integer den = xp * Integer(static_cast<long long>(2 * k + 1));
    Frac term{(k % 2 == 0) ? Integer(1) : Integer(-1), den};
    if (term.num.abs() * ten_scale < term.den) {   // |term| < 10^-scale ⇒ para (resto < |term|)
      return std::make_pair(sum, term);
    }
    sum = fadd(sum, term);
  }
}

/**
 * @details Calcula e pela série fatorial com cota rigorosa do resto.
 * @return Par soma truncada e cota geométrica do resto.
 */
std::pair<Frac, Frac> exp_series(unsigned scale) {
  const Integer ten_scale = Integer(10).pow(scale);
  Frac sum = frac_of(1);            // termo k=0: 1
  Integer factorial(1);             // k! corrente
  unsigned k = 1;                   // índice do candidato a próximo termo
  for (;;) {
    factorial = factorial * Integer(static_cast<long long>(k));
    Frac term{Integer(1), factorial};           // 1/k!
    if (term.num * ten_scale < term.den) {      // 1/k! < 10^-scale ⇒ primeiro omitido é u = 1/k!
      return std::make_pair(sum, make_frac(term.num * Integer(static_cast<long long>(k + 1)),
                                          term.den * Integer(static_cast<long long>(k))));
    }
    sum = fadd(sum, term);
    ++k;
  }
}

/**
 * @details Arredonda uma fração positiva para double por aritmética inteira, round-nearest.
 * @return Double arredondado deterministicamente a partir da fração.
 */
double rounded_double_from_positive_frac(const Frac& p) {
  // Expoente k tal que 2^k ≤ p/q < 2^(k+1): partida por bit_length, ajuste por comparação exacta.
  int k = p.num.bit_length() - p.den.bit_length();
  for (;;) {
    if (k + 1 >= 0 && p.num >= p.den * pow2(k + 1)) {   // p ≥ 2^(k+1)?
      ++k;
      continue;
    }
    const bool below = (k >= 0) ? (p.num < p.den * pow2(k))                    // p < 2^k?
                                : (p.num * pow2(-k) < p.den);                  // p·2^(−k) < d?
    if (below) { --k; continue; }
    break;
  }
  const int e = 52 - k;
  Integer numer_scaled = (e >= 0) ? p.num * pow2(e) : p.num;
  Integer den_scaled = (e < 0) ? p.den * pow2(-e) : p.den;
  Integer quotient = numer_scaled / den_scaled;
  const Integer remainder = numer_scaled % den_scaled;
  if (remainder * Integer(2) >= den_scaled) quotient = quotient + Integer(1);   // round-nearest
  if (quotient.bit_length() > 53) {   // arredondamento atingiu 2^53: renormaliza (q par, divisão exata)
    quotient = quotient / Integer(2);
    ++k;
  }
  return std::ldexp(static_cast<double>(quotient.to_long_long()), k - 52);
}

}  // namespace

TranscendentDigits transcendental_digits(const Expression& expression, long long requested_digits) {
  TranscendentDigits out;
  if (requested_digits <= 0) {
    out.refusal = TranscendentRefusal::InvalidDigitsRequest;
    return out;
  }
  const bool is_pi = is_constant_named(expression, "pi");
  const bool is_e = is_constant_named(expression, "e");
  if (!is_pi && !is_e) {
    // [ADIADO R6] Composição exigiria reabrir numeric_from_expression (pin [F1/rollout]) ou uma
    // segunda verdade de avaliação — recusa nomeada é a semântica honesta deste passo.
    out.refusal = TranscendentRefusal::ComposedDeferred;
    return out;
  }

  // Precisão CONSULTADA da config viva (machine_precision.hpp) — nenhum literal de política aqui.
  const MachinePrecision cfg = machine_precision();
  out.requested_digits = requested_digits;
  out.effective_digits =
      std::min(requested_digits, static_cast<long long>(machine_working_digits()));
  out.mantissa_bits = cfg.mantissa_bits;
  out.decimal_digits = cfg.decimal_digits;

  // Referência H-dígitos: distinguibilidade da config + guarda de 8 casas (guarda da casa, análoga
  // ao fator 2 do footprint — margem de segurança, não política de publicação).
  const unsigned scale = static_cast<unsigned>(cfg.decimal_digits) + 8u;

  Frac reference{};
  Frac truncation_bound{};
  if (is_pi) {
    const auto [a5, tail_five] = arctan_inverse(5, scale);
    const auto [a239, tail_239] = arctan_inverse(239, scale);
    reference = fsub(fmul(frac_of(16), a5), fmul(frac_of(4), a239));
    truncation_bound = fadd(fmul(frac_of(16), tail_five), fmul(frac_of(4), tail_239));
    out.symbol = "pi";
    out.method = "machin_leibniz";
  } else {
    const auto [e_sum, bound] = exp_series(scale);
    reference = e_sum;
    truncation_bound = bound;
    out.symbol = "e";
    out.method = "series_fatorial";
  }

  out.value = rounded_double_from_positive_frac(reference);
  out.truncation_error_bound = frac_to_double(truncation_bound);

  // Erro de representação MEDIDO em Q exato: frexp dá a decomposição binária EXATA do double
  // (value = M·2^(ex−53), M inteiro < 2^53); diff = |D(double) − referência| como Fraction.
  int exponent = 0;
  const double mantissa = std::frexp(out.value, &exponent);
  const Integer mant_integer(static_cast<long long>(std::ldexp(mantissa, 53)));   // exact
  Frac double_fraction = (exponent >= 53)
                             ? Frac{mant_integer * pow2(exponent - 53), Integer(1)}
                             : Frac{mant_integer, pow2(53 - exponent)};
  const Frac diff = fsub(double_fraction, reference);
  out.representation_error = frac_to_double(diff.num.abs(), diff.den);
  out.achieved_error = out.truncation_error_bound + out.representation_error;

  out.origin = NumericOrigin::MachineApproximation;   // rótulo obrigatório (R1/R2)
  out.available = true;
  return out;
}

// ===== [NUMV-DISTRIB] avaliador recursivo estrutural ==========================================
// Ver o contrato no header (homomorfismo do dono + propagação de erro documentada por operador).

namespace {

/* Cap de workload da potência iterada: |n| acima disto já não é homomorfismo simples — recusa
 * NOMEADA em vez de laço silencioso (outra frente seria exponentação por quadratura com cota
 * própria; fora da fatia "distributivas muito simples" do dono). */
constexpr long long kNumvPowerIterationCap = 1024;

/* Estado das DUAS trilhas de um nó. exact_ok marca se a trilha exato ainda vale (todas as folhas
 * até aqui dobram em Q); approx_* carrega valor+cota da trilha double (quando as folhas coubem).
 * method carrega a ÚLTIMA regra aplicada — rótulo auditável da trajetória (witness pattern R5). */
struct NumvTrack {
  bool exact_ok = true;
  Rational exact_value{};
  bool approx_ok = true;
  double approx_value = 0.0;
  double approx_error = 0.0;   // cota ABSOLUTA pior-caso (witness R5)
  // Complexo (escalar × i, nó Complex): partes re/im com cota em MÓDULO.
  bool complex_ok = false;
  double approx_re = 0.0;
  double approx_im = 0.0;
  double complex_error = 0.0;  // cota |Δz| pior-caso
  const char* method = nullptr;
};

/**
 * @details Monta um track complexo a partir de re, im e cotas parciais.
 * @return NumvTrack complexo com cota em módulo igual à soma das cotas parciais.
 */
NumvTrack numv_complex_track(double re, double im, double re_error, double im_error,
                             const char* method) {
  NumvTrack out;
  out.exact_ok = false;
  out.approx_ok = true;
  out.complex_ok = true;
  out.approx_re = re;
  out.approx_im = im;
  out.complex_error = re_error + im_error;
  out.method = method;
  return out;
}

struct NumvContext {
  long long digits = 0;
  const std::vector<Replacement>* bindings = nullptr;
  std::vector<Expression> resolving;   // pilha de símbolos em resolução (guarda de ciclo)
};

/* Recusa ou track: struct única de retorno dos helpers recursivos (ok ⇒ track válido). */
struct NumvStep {
  bool ok = false;
  NumvTrack track;
  long long integer_value = 0;   // carregado apenas nos passos de expoente inteiro
  NumvRefusal refusal = NumvRefusal::UnsupportedForm;
  const char* fn_name = nullptr;
};

/**
 * @details Monta um passo numv falho com recusa e nome de função opcional.
 * @return NumvStep com ok falso e canais de recusa preenchidos.
 */
NumvStep numv_step_fail(NumvRefusal refusal, const char* fn_name = nullptr) {
  NumvStep out;
  out.ok = false;
  out.refusal = refusal;
  out.fn_name = fn_name;
  return out;
}

/**
 * @details Monta um passo numv bem-sucedido a partir de um track.
 * @return NumvStep com ok verdadeiro e track dado.
 */
NumvStep numv_step_ok(const NumvTrack& track) {
  NumvStep out;
  out.ok = true;
  out.track = track;
  return out;
}

/**
 * @details Monta um passo numv bem-sucedido carregando um expoente inteiro.
 * @return NumvStep com ok verdadeiro e integer_value dado.
 */
NumvStep numv_step_exponent(long long value) {
  NumvStep out;
  out.ok = true;
  out.integer_value = value;
  return out;
}

/**
 * @details Monta uma avaliação numv recusada com motivo nomeado.
 * @return NumvEvaluated indisponível com refusal e fn_name opcional.
 */
NumvEvaluated numv_refuse_eval(NumvRefusal refusal, const char* fn_name = nullptr) {
  NumvEvaluated out;
  out.available = false;
  out.refusal = refusal;
  out.fn_name = fn_name;
  return out;
}

/**
 * @details Calcula a cota de erro de soma com arredondamento da máquina.
 * @return Δa + Δb mais eps·|a + b|.
 */
double numv_sum_bound(double a_value, double b_value, double a_error, double b_error) {
  /* Soma: Δ(a+b) = Δa + Δb (triangular) + arredondamento. A forma antiga
   * reutilizava a fórmula do PRODUTO (|a|·Δb + |b|·Δa) — conservadora, mas
   * superestimava até ~1000× quando as magnitudes diferiam e derrubava
   * effective_digits sem motivo (medido em audit; header documentava o erro). */
  return a_error + b_error + machine_eps() * std::fabs(a_value + b_value);
}

/**
 * @details Calcula a cota de erro de produto por valores parciais.
 * @return |a|·Δb + |b|·Δa + Δa·Δb mais eps·|a·b|.
 */
double numv_product_bound(double a_value, double b_value, double a_error, double b_error) {
  return std::fabs(a_value) * b_error + std::fabs(b_value) * a_error + a_error * b_error +
         machine_eps() * std::fabs(a_value * b_value);
}

/**
 * @details Calcula a cota de erro de quociente com arredondamento da máquina.
 * @return Cota do quociente escalada por 1/b², ou HUGE_VAL para denominador zero.
 */
double numv_quotient_bound(double a_value, double b_value, double a_error, double b_error) {
  const double scale = b_value * b_value;
  if (!(scale > 0.0)) return HUGE_VAL;   // inalcançável: combinador chamou APÓS a guarda de denom.≈0
  return (std::fabs(a_value) * b_error + std::fabs(b_value) * a_error + a_error * b_error) / scale +
         machine_eps() * std::fabs(a_value / b_value);
}

/**
 * @details Verifica se o denominador é indistinguível de zero na resolução da configuração.
 * @return true quando abaixo do limiar ou não finito.
 */
bool numv_denominator_indistinguishable_from_zero(double denominator, double numerator_scale) {
  const double threshold = machine_eps() * std::fmax(std::fabs(numerator_scale), 1.0);
  return std::fabs(denominator) <= threshold || !std::isfinite(denominator);
}

// Epílogo comum dos numv_finish_*: teto de dígitos efetivos (corretais,
// pedido e trabalho) e precisão da máquina. O `correct` já vem calculado
// por cada trilha (exata => working; approx/complex => floor(log10(|v|/Δ))).
void numv_finish_tail(NumvEvaluated& out, long long requested_digits, long long correct) {
  const long long working = static_cast<long long>(machine_working_digits());
  out.effective_digits = std::min(correct, std::min(requested_digits, working));
  out.mantissa_bits = machine_precision().mantissa_bits;
  out.decimal_digits = machine_precision().decimal_digits;
}

/**
 * @details Publica um resultado exato do avaliador numv.
 * @return NumvEvaluated exato de erro zero com dígitos efetivos limitados ao pedido e à precisão de trabalho.
 */
NumvEvaluated numv_finish_exact(long long requested_digits, const Rational& exact_value,
                                const char* method) {
  NumvEvaluated out;
  out.available = true;
  out.value = NumericValue(exact_value);
  out.origin = numeric_origin_of(out.value);          // rótulo DERIVADO — sem segunda verdade
  out.absolute_error_bound = 0.0;                     // trilha exata: cota ZERO por construção
  out.requested_digits = requested_digits;
  numv_finish_tail(out, requested_digits, static_cast<long long>(machine_working_digits()));
  out.method = method;
  return out;
}

/**
 * @details Publica um resultado aproximado do avaliador numv com cota de erro.
 * @return NumvEvaluated rotulado MachineApproximation com dígitos significativos corretos.
 * @note Aplica piso de um ulp para não afirmar exatidão.
 */
NumvEvaluated numv_finish_approx(long long requested_digits, double value, double error,
                                 const char* method) {
  /* Piso de 1 ULP: bound 0.0 em trilha aproximada afirmaria exatidão (medido:
   * exp(-745) denormal — eps·|v| subtransbordava para 0 e publicava eff=15).
   * Meio-ulp não serve: no menor denormal, 0.5·ulp subtransborda para 0. */
  if (value != 0.0 && std::isfinite(value)) {
    const double magnitude = std::fabs(value);
    const double ulp = std::nextafter(magnitude, HUGE_VAL) - magnitude;
    error = std::max(error, ulp);
  } else if (value == 0.0 && error == 0.0) {
    // Zero com cota zero publicava eff=working (exp(-1000) -> 0, erro 0, eff=15:
    // subfluxo para 0 não é exatidão). Piso de um subnormal mínimo: a cota segue
    // verdadeira (|verdade - 0| < subnormal para qualquer subfluxo) e eff cai a 0.
    error = std::numeric_limits<double>::denorm_min();
  }
  NumvEvaluated out;
  out.available = true;
  out.value = NumericValue::machine(value);
  out.origin = numeric_origin_of(out.value);          // MachineApproximation por derivação
  out.absolute_error_bound = error;
  out.requested_digits = requested_digits;
  /* Dígitos significativos CORRETOS: clamp(floor(log10(|v|/Δ)), 0, working) — definição clássica.
   * Δ==0 ⇒ todos os dígitos de trabalho; |v|==0 com Δ>0 ⇒ 0 dígitos relativos declarados. */
  const long long working = static_cast<long long>(machine_working_digits());
  long long correct = working;
  if (error > 0.0 && value != 0.0) {
    const double relative = std::fabs(value) / error;
    const long long floored = static_cast<long long>(std::floor(std::log10(relative)));
    correct = std::max(0LL, std::min(floored, working));
    /* EB-02: resultado com cota de erro na escala de eps da máquina (poucos
     * ulps de 1+|v|) é preciso à precisão da máquina mesmo quando |v| é
     * minúsculo (ex.: sin(pi) = 1.22e-16 com Δ = 1.22e-16): contar dígitos
     * relativos a |v| declarava 0 dígitos num resultado de máquina, cujo
     * contrato real é a cota ABSOLUTA (erro_acotado). Só vale na escala de
     * eps E para valores NORMAIS — denormais (ex.: exp(-745), Δ = 1 ulp
     * denormal = o próprio valor) mantêm 0 dígitos relativos. */
    if (std::isnormal(value) && error <= 16.0 * machine_eps() * (1.0 + std::fabs(value)))
      correct = working;
  } else if (error > 0.0) {
    correct = 0;
  }
  numv_finish_tail(out, requested_digits, correct);
  out.method = method;
  return out;
}

/**
 * @details Publica um resultado complexo do avaliador numv a partir do track.
 * @return NumvEvaluated complexo com partes e cota em módulo.
 */
NumvEvaluated numv_finish_complex(long long requested_digits, const NumvTrack& track) {
  NumvEvaluated out;
  out.available = true;
  out.is_complex = true;
  out.complex_re = track.approx_re;
  out.complex_im = track.approx_im;
  out.complex_error_bound = track.complex_error;
  out.value = NumericValue::machine(0.0);   // marcador: partes vivem em complex_*
  out.origin = NumericOrigin::MachineApproximation;
  out.absolute_error_bound = track.complex_error;
  out.requested_digits = requested_digits;
  const long long working = static_cast<long long>(machine_working_digits());
  const double magnitude = std::hypot(track.approx_re, track.approx_im);
  if (track.complex_error == 0.0 && magnitude != 0.0) {
    // Cota zero herdada de folhas exatas (ex.: (1+I)^100 por 100 multiplicações em
    // double): arredondamento de máquina não é zero — piso de 1 ulp de |z|,
    // aplicado aos DOIS campos (complex_error_bound é a cota de módulo).
    const double ulp_floor = std::nextafter(magnitude, HUGE_VAL) - magnitude;
    out.absolute_error_bound = ulp_floor;
    out.complex_error_bound = ulp_floor;
  }
  long long correct = working;
  if (out.absolute_error_bound > 0.0 && magnitude != 0.0) {
    const long long floored =
        static_cast<long long>(std::floor(std::log10(magnitude / out.absolute_error_bound)));
    correct = std::max(0LL, std::min(floored, working));
  } else if (out.absolute_error_bound > 0.0) {
    correct = 0;
  }
  numv_finish_tail(out, requested_digits, correct);
  out.method = track.method != nullptr ? track.method : "complexo";
  return out;
}

/**
 * @details Monta o resultado final escolhendo a trilha exata, complexa ou aproximada.
 * @return NumvEvaluated da trilha disponível, ou recusa MagnitudeOutsideDouble sem nenhuma trilha.
 */
NumvEvaluated numv_assemble(long long requested_digits, const NumvTrack& track) {
  /* REGRA INEGOCIÁVEL nos dois sentidos: trilha exata disponível ⇒ publica EXATO (promoção
   * silenciosa aprox→exato jamais existe); caso contrário approx ROTULADO (folha aproximada torna
   * o resultado aproximado composition-wise — promoção exato→aprox também não é silenciosa: o kind
   * DERIVA do variant da facade). Sem nenhuma das duas ⇒ ausência nomeada. */
  const char* method = track.method != nullptr ? track.method : "structural_recursive";
  if (track.complex_ok) return numv_finish_complex(requested_digits, track);
  if (track.exact_ok) return numv_finish_exact(requested_digits, track.exact_value, method);
  if (track.approx_ok)
    return numv_finish_approx(requested_digits, track.approx_value, track.approx_error, method);
  return numv_refuse_eval(NumvRefusal::MagnitudeOutsideDouble);
}

/**
 * @details Combina dois tracks por operador aritmético, preservando trilhas exata e aproximada.
 * @param op operador '+', '-', '*' ou '/'.
 * @return NumvStep com o track combinado, ou recusa nomeada para divisão por zero ou denominador próximo de zero.
 */
NumvStep numv_combine(char op, const NumvTrack& left, const NumvTrack& right) {
  if (left.complex_ok || right.complex_ok) {
    if (!left.approx_ok || !right.approx_ok)
      return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
    const double a_re = left.complex_ok ? left.approx_re : left.approx_value;
    const double a_im = left.complex_ok ? left.approx_im : 0.0;
    const double a_err = left.complex_ok ? left.complex_error : left.approx_error;
    const double b_re = right.complex_ok ? right.approx_re : right.approx_value;
    const double b_im = right.complex_ok ? right.approx_im : 0.0;
    const double b_err = right.complex_ok ? right.complex_error : right.approx_error;
    double re = 0.0, im = 0.0, err = 0.0;
    switch (op) {
      case '+':
        re = a_re + b_re; im = a_im + b_im;
        err = a_err + b_err + machine_eps() * std::hypot(re, im);
        break;
      case '-':
        re = a_re - b_re; im = a_im - b_im;
        err = a_err + b_err + machine_eps() * std::hypot(re, im);
        break;
      case '*':
        re = a_re * b_re - a_im * b_im;
        im = a_re * b_im + a_im * b_re;
        err = std::hypot(b_re, b_im) * a_err + std::hypot(a_re, a_im) * b_err + a_err * b_err +
              machine_eps() * std::hypot(re, im);  /* arredondamento do produto em double */
        break;
      
      default: {
        if (numv_denominator_indistinguishable_from_zero(std::hypot(b_re, b_im),
                                                         std::hypot(a_re, a_im)))
          return numv_step_fail(NumvRefusal::DenominatorNearZero);
        const double scale = b_re * b_re + b_im * b_im;
        re = (a_re * b_re + a_im * b_im) / scale;
        im = (a_im * b_re - a_re * b_im) / scale;
        err = (std::hypot(a_re, a_im) * b_err + std::hypot(b_re, b_im) * a_err + a_err * b_err) /
                  scale +
              machine_eps() * std::hypot(re, im);
        break;
      }
    
    }
    if (!std::isfinite(re) || !std::isfinite(im))
      return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
    return numv_step_ok(numv_complex_track(re, im, 0.0, err,
                                           op == '*' ? "produto_complexo" :
                                           op == '/' ? "quociente_complexo" : "soma_complexa"));
  }
  NumvTrack out;
  if (left.exact_ok && right.exact_ok) {
    const NumericValue l(left.exact_value);
    const NumericValue r(right.exact_value);
    // numeric_* devolvem optional (audit P0 #1/#2): exato+exato nunca é nullopt para
    // add/sub/mul (canon_rat_* infalível) e só é nullopt para div por zero.
    const std::optional<NumericValue> result_opt = [&] {
      switch (op) {
        case '+': return numeric_add(l, r);
        case '-': return numeric_sub(l, r);
        case '*': return numeric_mul(l, r);
        
        default: return numeric_div(l, r);
      
      }
    }();
    if (!result_opt.has_value()) return numv_step_fail(NumvRefusal::DivisionByZero);
    const NumericValue& result = result_opt.value();  // named local: vive o escopo
    const auto rational_result = result.to_rational();   // exato+exato nunca promote (tabela §10)
    out.exact_ok = rational_result.has_value();
    if (out.exact_ok) {
      out.exact_value = *rational_result;
    } else {
      out.approx_ok = result.to_double().has_value();
      if (out.approx_ok) out.approx_value = *result.to_double();
    }
  } else {
    out.exact_ok = false;
  }
  if (left.approx_ok && right.approx_ok) {
    out.approx_ok = true;
    switch (op) {
      case '+':
        out.approx_value = left.approx_value + right.approx_value;
        out.approx_error = numv_sum_bound(left.approx_value, right.approx_value, left.approx_error,
                                          right.approx_error);
        out.method = "soma_cotas";
        break;
      case '-':
        out.approx_value = left.approx_value - right.approx_value;
        out.approx_error = numv_sum_bound(left.approx_value, -right.approx_value, left.approx_error,
                                          right.approx_error);
        out.method = "soma_cotas";
        break;
      case '*':
        out.approx_value = left.approx_value * right.approx_value;
        out.approx_error = numv_product_bound(left.approx_value, right.approx_value,
                                              left.approx_error, right.approx_error);
        out.method = "produto_valores_parciais";
        break;
      
      default: {
        /* GUARDA HONESTA denominador≈0 (dono): recusa NOMEADA, jamais inf/NaN disfarçado. */
        if (numv_denominator_indistinguishable_from_zero(right.approx_value, left.approx_value))
          return numv_step_fail(NumvRefusal::DenominatorNearZero);
        out.approx_value = left.approx_value / right.approx_value;
        out.approx_error = numv_quotient_bound(left.approx_value, right.approx_value,
                                               left.approx_error, right.approx_error);
        out.method = "quociente_guarda_eps";
      }
    
    }
  } else {
    out.approx_ok = false;
  }
  // Overflow real (1e308 * 1e308 = inf) não pode publicar como valor com bound inf:
  // recusa nomeada, mesma disciplina do ramo complexo (isfinite) e do n_evaluate.
  if (out.approx_ok && !std::isfinite(out.approx_value))
    return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
  return numv_step_ok(out);
}

/**
 * @details Verifica se um racional converte em double sem perda, pela forma binária.
 * @return true quando denominador é 1 ou potência de 2 e o numerador cabe na mantissa.
 */
bool numv_rational_is_double_exact(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) return false;
  const Integer numerator = value.numerator().abs();
  const Integer denominator = value.denominator();
  const long long mantissa = static_cast<long long>(machine_precision().mantissa_bits);
  if (denominator == Integer{1})
    return numerator.bit_length() <= static_cast<int>(mantissa);
  // denominador díadico: potências de 2 puras (divide por 2 enquanto for par)
  Integer shifted = denominator;
  int twos = 0;
  while (!shifted.is_zero() && (shifted % Integer{2}) == Integer{0}) {
    shifted = shifted / Integer{2};
    ++twos;
  }
  if (shifted != Integer{1}) return false;   // não era potência de 2 pura (resto ≠ 1)
  return numerator.bit_length() + twos <= static_cast<int>(mantissa);
}

NumvStep numv_leaf(const Expression& node, NumvContext& ctx);   // adiantamento (uso em bindings)
NumvStep numv_evaluate_node(const Expression& node, NumvContext& ctx);   // adiantamento (bindings)
NumvStep numv_fractional_power(const NumvTrack& base, const Rational& exponent);

/**
 * @details Calcula potência fracionária real para base positiva com intervalo de erro estritamente positivo.
 * @return Track aproximado com cota por derivada no endpoint, ou recusa para base ou intervalo tocando zero.
 */
NumvStep numv_fractional_power(const NumvTrack& base, const Rational& exponent) {
  if (base.complex_ok || !base.approx_ok)
    return numv_step_fail(NumvRefusal::UnsupportedForm);
  const double x = base.approx_value;
  const double delta = base.approx_error;
  if (!(x > 0.0) || !(x - delta > 0.0))
    return numv_step_fail(NumvRefusal::UnsupportedForm);
  if (!exponent.numerator().fits_long_long() || !exponent.denominator().fits_long_long())
    return numv_step_fail(NumvRefusal::ExponentBeyondCap);
  const double a = static_cast<double>(exponent.numerator().to_long_long()) /
                   static_cast<double>(exponent.denominator().to_long_long());
  const double y = std::pow(x, a);
  if (!std::isfinite(y)) return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
  const double endpoint = a > 1.0 ? x + delta : x - delta;
  const double dmax = std::fabs(a) * std::pow(endpoint, a - 1.0);
  NumvTrack out;
  out.exact_ok = false;
  out.approx_ok = true;
  out.approx_value = y;
  out.approx_error = dmax * delta + machine_eps() * std::fabs(y);
  out.method = "potencia_fracionaria";
  return numv_step_ok(out);
}

/**
 * @details Calcula potência fracionária de ramo principal z^a = exp(a·Log z) para base geral.
 * @return Track complexo com cota radial, ou recusa quando o disco de erro toca zero.
 */
NumvStep numv_principal_complex_power(const NumvTrack& base, const Rational& exponent) {
  double re = 0.0;
  double im = 0.0;
  double delta = 0.0;
  if (base.complex_ok) {
    re = base.approx_re;
    im = base.approx_im;
    delta = base.complex_error;
  } else if (base.approx_ok) {
    re = base.approx_value;
    delta = base.approx_error;
  } else {
    return numv_step_fail(NumvRefusal::UnsupportedForm);
  }
  const double r = std::hypot(re, im);
  if (!(r - delta > 0.0) || !std::isfinite(r))
    return numv_step_fail(NumvRefusal::UnsupportedForm);   // disco toca 0: arg indeterminado
  if (!exponent.numerator().fits_long_long() || !exponent.denominator().fits_long_long())
    return numv_step_fail(NumvRefusal::ExponentBeyondCap);
  const double a = static_cast<double>(exponent.numerator().to_long_long()) /
                   static_cast<double>(exponent.denominator().to_long_long());
  const double magnitude = std::pow(r, a);
  if (!std::isfinite(magnitude)) return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
  const double phi = a * std::atan2(im, re);
  const double out_re = magnitude * std::cos(phi);
  const double out_im = magnitude * std::sin(phi);
  if (!std::isfinite(out_re) || !std::isfinite(out_im))
    return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
  /* sup|d(z^a)/dz| = |a|*rho^(a-1) no disco de erro: extremidade r+delta (a>1)
   * ou r-delta (a<1), nunca o centro r. */
  const double rho = (a > 1.0) ? r + delta : (a < 1.0 ? std::max(r - delta, 0.0) : r);
  const double error = std::fabs(a) * std::pow(rho, a - 1.0) * delta + machine_eps() * magnitude;
  return numv_step_ok(numv_complex_track(out_re, out_im, 0.0, error,
                                         "potencia_fracionaria_principal"));
}

/**
 * @details Avalia uma folha numv decidida pelo tipo do nó.
 * @return Track da folha exata, aproximada ou complexa, ou recusa nomeada para símbolo sem binding ou forma fora da rota.
 */
NumvStep numv_leaf(const Expression& node, NumvContext& ctx) {
  NumvTrack track;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (node.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(node.type().subtype)) {
        case NumericNodeType::Rational: {
          const std::optional<Rational> rat = node.try_rational();
          if (!rat.has_value()) return numv_step_fail(NumvRefusal::UnsupportedForm);
          track.exact_ok = true;
          track.exact_value = *rat;
          const std::optional<double> as_double = NumericValue(*rat).to_double();
          track.approx_ok = as_double.has_value();
          if (track.approx_ok) {
            track.approx_value = *as_double;
            track.approx_error = numv_rational_is_double_exact(*rat)
                                     ? 0.0
                                     : machine_eps() * std::fabs(*as_double) + machine_eps();
            track.method = "folha_exata";
          }
          // Trilha exata vale mesmo sem representação em double (10^400):
          // numv_assemble publica o exato; approx_ok=false apenas corta a trilha double.
          return numv_step_ok(track);
        }
        case NumericNodeType::Approximate: {
          const std::optional<double> payload = node.try_numeric_payload();
          if (!payload.has_value()) return numv_step_fail(NumvRefusal::UnsupportedForm);
          /* Erro ARMazenado no nó (approx(v,eps)) tem prioridade; sem ele, a
           * origem é desconhecida ⇒ cota por CONVENÇÃO ulp (eps·|v| + eps). */
          track.exact_ok = false;                       // ilha é APROXIMADA por tipo — sem volta mágica
          track.approx_ok = std::isfinite(*payload);
          track.approx_value = *payload;
          track.approx_error = node.numeric_error() > 0.0
                                   ? node.numeric_error()
                                   : machine_eps() * std::fabs(*payload) + machine_eps();
          track.method = "folha_ilha";
          return track.approx_ok ? numv_step_ok(track)
                                 : numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
        }
        case NumericNodeType::Complex:
          return numv_step_fail(NumvRefusal::UnsupportedForm);
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(node.type().subtype)) {
        case AtomicNodeType::Constant: {
          if (is_constant_named(node, "I")) {
            NumvTrack unit = numv_complex_track(0.0, 1.0, 0.0, 0.0, "folha_imaginaria");
            return numv_step_ok(unit);
          }
          /* π/e BRUTOS: digitização pela infra existente (transcendental_digits — config consultada). */
          const TranscendentDigits d = transcendental_digits(node, ctx.digits);
          if (!d.available) {
            return numv_step_fail(d.refusal == TranscendentRefusal::InvalidDigitsRequest
                                      ? NumvRefusal::InvalidDigitsRequest
                                      : NumvRefusal::UnsupportedForm);
          }
          track.exact_ok = false;
          track.approx_ok = true;
          track.approx_value = d.value;
          track.approx_error = d.achieved_error;   // witness trunc+rep da folha digitada
          track.method = "folha_digitada";
          return numv_step_ok(track);
        }
        case AtomicNodeType::Symbol: {
          if (ctx.bindings == nullptr) return numv_step_fail(NumvRefusal::SymbolNotBound);
          for (const Replacement& binding : *ctx.bindings) {
            if (!expr_equal(binding.from, node)) continue;
            for (const Expression& resolving_symbol : ctx.resolving) {
              if (expr_equal(resolving_symbol, node))
                return numv_step_fail(NumvRefusal::BindingCycle);   // laço evitado por AUSÊNCIA
            }
            ctx.resolving.push_back(node);
            NumvStep resolved = numv_evaluate_node(binding.to, ctx);   // o BINDING usa o valor dele
            ctx.resolving.pop_back();
            return resolved;
          }
          return numv_step_fail(NumvRefusal::SymbolNotBound);
        }
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(node.type().subtype)) {
        case AlgebraicNodeType::Add:
          return numv_step_fail(NumvRefusal::UnsupportedForm);
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(node.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(node.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(node.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(node.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(node.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(node.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return numv_step_fail(NumvRefusal::UnsupportedForm);
}

/**
 * @details Valida um expoente inteiro dentro do teto de iteração.
 * @return Passo com expoente inteiro, ou recusa NonIntegerExponent ou ExponentBeyondCap.
 */
NumvStep numv_integer_exponent(const Expression& exponent) {
  /* Expoente do PARSER ('2/2' vira mul(2,pow(2,-1))) não é nó Rational: lê-se
   * o racional exato via full_simplify (mesma dobra da perna fracionária). */
  const std::optional<Rational> rat = exponent.try_rational()
                                          ? exponent.try_rational()
                                          : full_simplify(exponent).try_rational();
  if (!rat.has_value() || !rat->is_integer())
    return numv_step_fail(NumvRefusal::NonIntegerExponent);
  if (!rat->numerator().fits_long_long()) return numv_step_fail(NumvRefusal::ExponentBeyondCap);
  const long long value = rat->numerator().to_long_long();
  const unsigned long long magnitude =
      value < 0 ? 0ULL - static_cast<unsigned long long>(value)
                : static_cast<unsigned long long>(value);
  if (magnitude > kNumvPowerIterationCap)
    return numv_step_fail(NumvRefusal::ExponentBeyondCap);
  return numv_step_exponent(value);
}

/**
 * @details Dobro os filhos de um operador combinando recursivamente.
 * @return Passo acumulado do operador, ou a primeira recusa encontrada.
 */
NumvStep numv_fold_children(char op, const std::vector<Expression>& children, NumvContext& ctx) {
  if (children.empty()) return numv_step_fail(NumvRefusal::UnsupportedForm);
  NumvStep accumulator = numv_evaluate_node(children[0], ctx);
  for (std::size_t k = 1u; accumulator.ok && k < children.size(); ++k) {
    const NumvStep operand = numv_evaluate_node(children[k], ctx);
    if (!operand.ok) return operand;
    accumulator = numv_combine(op, accumulator.track, operand.track);
  }
  return accumulator;
}

/**
 * @details Calcula potência inteira por produto iterado da base, com teto de workload.
 * @return Track da potência, ou recusa para base ou denominador fora do alcance.
 */
NumvStep numv_power(const NumvTrack& base, long long exponent) {
  if (exponent == 0) {
    /* identidade t^0 = 1 (EXATA mesmo sobre base aproximada: multiplicar por 1 não introduz erro).
     * A trilha approx precisa nascer preenchida: numv_evaluate_complex lia approx_value=0.0
     * de um track só-exato e fabricava Complex(pow(2,0), 1) = 0+i (bug medido). */
    NumvTrack identity;
    identity.exact_ok = true;
    identity.exact_value = Rational{1};
    identity.approx_ok = true;
    identity.approx_value = 1.0;
    identity.approx_error = 0.0;
    identity.method = "identidade_potencia_zero";
    return numv_step_ok(identity);
  }
  const bool negative = exponent < 0;
  const long long iterations = negative ? -exponent : exponent;
  /* base^n = PRODUTÓRIO de n cópias da base: acumula a partir da identidade multiplicando pela
   * base `iterations` vezes — cada lançamento aplica a regra do produto (cotas documentadas). */
  NumvTrack accumulator;
  accumulator.exact_ok = true;
  accumulator.exact_value = Rational{1};
  accumulator.approx_ok = true;
  accumulator.approx_value = 1.0;
  accumulator.approx_error = 0.0;
  for (long long k = 0; k < iterations; ++k) {
    const NumvStep step = numv_combine('*', accumulator, base);
    if (!step.ok) return step;
    accumulator = step.track;
  }
  if (!negative) return numv_step_ok(accumulator);
  NumvTrack one;
  one.exact_ok = true;
  one.exact_value = Rational{1};
  one.approx_ok = true;
  one.approx_value = 1.0;
  one.approx_error = 0.0;
  return numv_combine('/', one, accumulator);
}

/* Cota de erro de f(x) quando o argumento carrega erro δ: |f(x±δ) − f(x)| ≤ L·δ,
 * com L = máximo de |f′| sobre o INTERVALO [x−δ, x+δ] (mesma disciplina do endpoint
 * de numv_fractional_power). A cota genérica antiga `δ·(1+|f|)` MENTIA perto de
 * singularidades (medido: asin(1−2⁻⁵³) errava 1.5e-8 com bound 1.5e-15; tan perto
 * de π/2 errava 3.6e16 com bound 13) — a derivada é ilimitada ali, não 1+|f|.
 * Intervalo que toca polo/borda de domínio ⇒ refuse (erro ilimitado, ausência
 * nomeada); floor/sign descontínuos ⇒ step (erro ≤ 1 se o salto está no intervalo).
 * Zeta/HarmonicNumber mantêm o caminho legacy (pisos próprios abaixo). */
struct FnErrorBound {
  bool refuse = false;
  bool step = false;
  bool legacy = false;
  double lipschitz = 0.0;
};

/**
 * @details Calcula a cota de Lipschitz de f sobre o intervalo de erro do argumento.
 * @return FnErrorBound com Lipschitz, flag de recusa, salto ou caminho legacy.
 */
namespace {

FnErrorBound lipschitz_bound(double value) {
  FnErrorBound b;
  b.lipschitz = value;
  return b;
}

/* Polo em π/2 + kπ: intervalo que contém um polo ⇒ erro ilimitado. */
FnErrorBound fn_error_bound_tan(double lo, double hi) {
  const double half_pi = std::acos(-1.0) / 2.0;
  if (std::floor((hi - half_pi) / std::acos(-1.0)) !=
      std::floor((lo - half_pi) / std::acos(-1.0)))
    return FnErrorBound{true};
  return lipschitz_bound(1.0 + std::max(std::tan(lo) * std::tan(lo), std::tan(hi) * std::tan(hi)));
}

/* Polo em inteiro ≤ 0 dentro do intervalo (ceil(lo) é o menor inteiro ≥ lo)
 * ⇒ refuse; senão L = 2·max|ψ·Γ| nas pontas (fator 2: |Γ′| não é monotônico —
 * cota ESTIMADA, mesma disciplina de ζ). */
FnErrorBound fn_error_bound_gamma(double lo, double hi) {
  if (std::ceil(lo) <= 0.0 && std::ceil(lo) <= hi) return FnErrorBound{true};
  double worst = 0.0;
  for (const double endpoint : {lo, hi}) {
    const auto psi = num_detail::digamma_real(endpoint);
    const double gamma = std::tgamma(endpoint);
    if (!psi || !std::isfinite(gamma) || !std::isfinite(*psi)) return FnErrorBound{true};
    worst = std::max(worst, std::fabs(*psi * gamma));
  }
  return lipschitz_bound(2.0 * worst);
}

/* W′(x) = W(x)/(x·(1+W(x))): ilimitada na ramificação x = −1/e e, p/ Wm1, em 0. */
FnErrorBound fn_error_bound_lambert(FnKind kind, double lo, double hi) {
  const double branch = -1.0 / std::exp(1.0);
  if (lo <= branch && hi >= branch) return FnErrorBound{true};
  if (kind == FnKind::LambertWm1 && hi >= 0.0) return FnErrorBound{true};
  double worst = 0.0;
  for (const double endpoint : {lo, hi}) {
    if (endpoint == 0.0) return FnErrorBound{true};
    const auto digitized = num_detail::digitize_fn(kind, endpoint);
    if (digitized.status != num_detail::FnDigitization::Status::Value || digitized.value == -1.0)
      return FnErrorBound{true};
    worst = std::max(worst, std::fabs(digitized.value / (endpoint * (1.0 + digitized.value))));
  }
  return lipschitz_bound(worst);
}

/* Ei'(x) = e^x/x: singular em 0 (intervalo que toca 0 ⇒ recusa nomeada). */
FnErrorBound fn_error_bound_ei(double lo, double hi) {
  if (lo <= 0.0 && hi >= 0.0) return FnErrorBound{true};
  return lipschitz_bound(std::max(std::fabs(std::exp(lo) / lo), std::fabs(std::exp(hi) / hi)));
}

}  // namespace

FnErrorBound fn_error_bound(FnKind kind, double x, double delta) {
  if (delta == 0.0) return FnErrorBound{false, false, false, 0.0};  // argumento exato: só arredondamento
  const double lo = x - delta, hi = x + delta;
  const double max_abs = std::max(std::fabs(lo), std::fabs(hi));
  auto lipschitz = [](double value) { FnErrorBound b; b.lipschitz = value; return b; };
  switch (kind) {
    case FnKind::Sin: case FnKind::Cos: case FnKind::ArcTan: case FnKind::Tanh:
    case FnKind::Abs: case FnKind::Si:
      return lipschitz(1.0);
    case FnKind::Tan: return fn_error_bound_tan(lo, hi);
    case FnKind::ArcSin: case FnKind::ArcCos:
      if (max_abs >= 1.0) return FnErrorBound{true};  // derivada ilimitada em ±1
      return lipschitz(1.0 / std::sqrt(1.0 - max_abs * max_abs));
    case FnKind::ArcSinh:
      // arcsinh′(x) = 1/sqrt(1+x²) ≤ 1 para todo x real: cota global 1.
      return lipschitz(1.0);
    case FnKind::ArcCosh:
      // arccosh′(x) = 1/sqrt(x²−1), decrescente para x > 1: máximo em lo;
      // intervalo que toca x ≤ 1 (singularidade/domínio) ⇒ recusa nomeada.
      if (!(lo > 1.0)) return FnErrorBound{true};
      return lipschitz(1.0 / std::sqrt(lo * lo - 1.0));
    case FnKind::ArcTanh:
      // arctanh′(x) = 1/(1−x²), crescente em |x|: máximo em max_abs;
      // intervalo que toca |x| ≥ 1 (singularidade/domínio) ⇒ recusa nomeada.
      if (max_abs >= 1.0) return FnErrorBound{true};
      return lipschitz(1.0 / (1.0 - max_abs * max_abs));
    case FnKind::Sinh: return lipschitz(std::cosh(max_abs));
    case FnKind::Cosh: return lipschitz(std::sinh(max_abs));
    case FnKind::Exp: return lipschitz(std::exp(hi));
    case FnKind::Log:
      if (!(lo > 0.0)) return FnErrorBound{true};  // intervalo toca 0: derivada ilimitada
      return lipschitz(1.0 / lo);
    case FnKind::Erf: return lipschitz(2.0 / std::sqrt(std::acos(-1.0)));
    // |erfi'(x)| = (2/√π)·e^{x²} cresce com |x|: máximo no endpoint de
    // maior módulo (em intervalo negativo, hi² subestimaria a cota).
    case FnKind::Ci:
      // Ci'(x) = cos(x)/x: singular em 0. Intervalo que toca 0 ⇒ recusa;
      // senão |Ci'| ≤ 1/|x| ≤ 1/lo (lo é o menor x do intervalo > 0).
      if (!(lo > 0.0)) return FnErrorBound{true};
      return lipschitz(1.0 / lo);
    case FnKind::Erfi: return lipschitz(2.0 * std::exp(max_abs * max_abs) / std::sqrt(std::acos(-1.0)));
    case FnKind::Gamma: return fn_error_bound_gamma(lo, hi);
    case FnKind::Floor:
      return FnErrorBound{false, std::floor(lo) != std::floor(hi), false, 0.0};
    case FnKind::Ceiling:
      return FnErrorBound{false, std::ceil(lo) != std::ceil(hi), false, 0.0};
    case FnKind::Sign:
      return FnErrorBound{false, lo <= 0.0 && hi >= 0.0, false, 0.0};
    case FnKind::LambertW: case FnKind::LambertWm1:
      return fn_error_bound_lambert(kind, lo, hi);
    case FnKind::Ei: return fn_error_bound_ei(lo, hi);
    case FnKind::Zeta: case FnKind::HarmonicNumber: {
      FnErrorBound b; b.legacy = true; return b;
    }
    case FnKind::None:

    case FnKind::BigO:

    case FnKind::Binomial:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::ZetaDeriv:

    
    default: return FnErrorBound{true};
  
  }
}

/**
 * @details Avalia um nó da árvore estruturalmente, despachando operadores, potências, complexos e Fn.
 * @return NumvStep com track avaliado, ou recusa nomeada para forma fora da rota.
 */
NumvStep numv_evaluate_pow(const Expression& node, NumvContext& ctx);
NumvStep numv_evaluate_complex(const Expression& node, NumvContext& ctx);
NumvStep numv_evaluate_fn(const Expression& node, NumvContext& ctx);
NumvStep numv_evaluate_fn_2arg(const Expression& node, NumvContext& ctx, FnKind kind);
NumvStep numv_evaluate_fn_1arg(const Expression& node, NumvContext& ctx, FnKind kind);
NumvStep numv_evaluate_pow(const Expression& node, NumvContext& ctx) {

      if (ast_arg_count(node) != 2u) return numv_step_fail(NumvRefusal::UnsupportedForm);
      /* Expoente do PARSER ('1/2' vira mul(1,pow(2,-1))) não é nó Rational: lê-se o
       * racional exato via full_simplify (mesma dobra de nonzero_canon). */
      const std::optional<Rational> expo =
          ast_arg_at(node, 1).try_rational() ? ast_arg_at(node, 1).try_rational()
                                             : full_simplify(ast_arg_at(node, 1)).try_rational();
      if (expo && !expo->is_integer()) {
        const NumvStep base_step = numv_evaluate_node(ast_arg_at(node, 0), ctx);
        if (!base_step.ok) return base_step;
        /* [A4] Base positiva real segue a cota real (perna antiga); base negativa ou complexa
         * usa o ramo principal z^a = exp(a·Log z) — sqrt(-1)=I deixa de ser ausência. */
        const bool real_positive = !base_step.track.complex_ok && base_step.track.approx_ok &&
                                   base_step.track.approx_value > 0.0;
        return real_positive ? numv_fractional_power(base_step.track, *expo)
                             : numv_principal_complex_power(base_step.track, *expo);
      }
      // Expoente NÃO racional (ex.: e^I, 2^pi, z^(1+i)): antes caía em
      // NonIntegerExponent. Ramo principal z^w = exp(w·Log z) — mesmo princípio
      // de numv_principal_complex_power, agora com w complexo/real não-racional.
      {
        const NumvStep exponent_step = numv_evaluate_node(ast_arg_at(node, 1), ctx);
        if (!exponent_step.ok) return exponent_step;   // símbolo livre etc.: recusa do nó
        const bool exponent_complex = exponent_step.track.complex_ok;
        const bool exponent_real_noninteger = !exponent_complex && exponent_step.track.approx_ok &&
            !(exponent_step.track.exact_ok && exponent_step.track.exact_value.is_integer());
        if (exponent_complex || exponent_real_noninteger) {
          const NumvStep base_step = numv_evaluate_node(ast_arg_at(node, 0), ctx);
          if (!base_step.ok) return base_step;
          const double base_re = base_step.track.complex_ok ? base_step.track.approx_re : base_step.track.approx_value;
          const double base_im = base_step.track.complex_ok ? base_step.track.approx_im : 0.0;
          const double base_err = base_step.track.complex_ok ? base_step.track.complex_error : base_step.track.approx_error;
          const double radius = std::hypot(base_re, base_im);
          if (!(radius - base_err > 0.0) || !std::isfinite(radius))
            return numv_step_fail(NumvRefusal::UnsupportedForm);   // disco toca 0: Log indeterminado
          const double exp_re = exponent_complex ? exponent_step.track.approx_re : exponent_step.track.approx_value;
          const double exp_im = exponent_complex ? exponent_step.track.approx_im : 0.0;
          const double exp_err = exponent_complex ? exponent_step.track.complex_error : exponent_step.track.approx_error;
          const std::complex<double> log_base{std::log(radius), std::atan2(base_im, base_re)};
          const std::complex<double> powered_arg{exp_re * log_base.real() - exp_im * log_base.imag(),
                                                 exp_re * log_base.imag() + exp_im * log_base.real()};
          const std::complex<double> value = std::exp(powered_arg);
          if (!std::isfinite(value.real()) || !std::isfinite(value.imag()))
            return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
          const double w_mag = std::hypot(exp_re, exp_im);
          const double error = std::abs(value) * (w_mag * base_err / radius +
                                                  std::abs(log_base) * exp_err + machine_eps()) +
                               machine_eps();
          return numv_step_ok(numv_complex_track(value.real(), value.imag(), 0.0, error,
                                                 "potencia_expoente_complexo_principal"));
        }
      }
      const NumvStep exponent_step = numv_integer_exponent(ast_arg_at(node, 1));
      if (!exponent_step.ok) return exponent_step;
      const NumvStep base_step = numv_evaluate_node(ast_arg_at(node, 0), ctx);
      if (!base_step.ok) return base_step;
      NumvStep powered = numv_power(base_step.track, exponent_step.integer_value);
      if (powered.ok && powered.track.method != nullptr)
        powered.track.method = "potencia_inteira_iterada";
      return powered;
}

NumvStep numv_evaluate_complex(const Expression& node, NumvContext& ctx) {

      if (ast_arg_count(node) != 2u) return numv_step_fail(NumvRefusal::UnsupportedForm);
      const NumvStep re_step = numv_evaluate_node(ast_arg_at(node, 0), ctx);
      if (!re_step.ok) return re_step;
      const NumvStep im_step = numv_evaluate_node(ast_arg_at(node, 1), ctx);
      if (!im_step.ok) return im_step;
      if (re_step.track.complex_ok || im_step.track.complex_ok)
        return numv_step_fail(NumvRefusal::UnsupportedForm);   // Complex de Complex: fora
      if (!re_step.track.approx_ok || !im_step.track.approx_ok)
        return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);  // sem trilha double: não inventar
      if (im_step.track.exact_ok && im_step.track.exact_value.is_zero())
        return re_step;   // imaginação exata zero: colapsa para a trilha real
      return numv_step_ok(numv_complex_track(re_step.track.approx_value,
                                             im_step.track.approx_value,
                                             re_step.track.approx_error,
                                             im_step.track.approx_error, "complexo"));
}

/* Cota de Beta por derivada: ∂log Beta/∂a = ψ(a) − ψ(a+b),
 * ∂log Beta/∂b = ψ(b) − ψ(a+b) — ilimitada perto de polos de Γ (medido:
 * Beta(1e-8,1) publicava bound 2.2e-8 com sensibilidade 1e16·δ ≈ 2.2).
 * Intervalo que contém polo ⇒ recusa. */
/**
 * @details Calcula a cota de erro de Beta(a, b) por derivada (digamma de a, b e a+b).
 * @param first Trilha avaliada do primeiro argumento.
 * @param second Trilha avaliada do segundo argumento.
 * @param value Valor digitizado de Beta.
 * @return Passo avaliado com cota por derivada, ou recusa quando um intervalo contém polo de Γ.
 * @note Intervalo que contém polo de Γ (inteiro ≤ 0) devolve recusa nomeada.
 */
NumvStep numv_fn_2arg_beta_bound(const NumvTrack& first, const NumvTrack& second,
                                 double value) {
  const double a = first.approx_value, b = second.approx_value;
  const double da = first.approx_error, db = second.approx_error;
  auto pole_inside = [](double lo, double hi) {
    return std::ceil(lo) <= 0.0 && std::ceil(lo) <= hi;  // inteiro ≤ 0 em [lo, hi]
  };
  if (pole_inside(a - da, a + da) || pole_inside(b - db, b + db) ||
      pole_inside(a + b - da - db, a + b + da + db))
    return numv_step_fail(NumvRefusal::UnsupportedForm);
  const auto pa = num_detail::digamma_real(a);
  const auto pb = num_detail::digamma_real(b);
  const auto pab = num_detail::digamma_real(a + b);
  if (!pa || !pb || !pab) return numv_step_fail(NumvRefusal::UnsupportedForm);
  NumvTrack out;
  out.exact_ok = false;
  out.approx_ok = true;
  out.approx_value = value;
  out.approx_error = std::fabs(value) *
                          (std::fabs(*pa - *pab) * da + std::fabs(*pb - *pab) * db) +
                      machine_eps() * std::fabs(value);
  out.method = "folha_digitada_2arg";
  return numv_step_ok(out);
}

/* Cota de polygamma(0, z) por derivada |ψ′(z)|·δz (trigamma) — a genérica
 * mente perto de polos (medido: ψ(1/2) errava 8.9e-16 com bound 6.6e-16).
 * Piso de acumulação do digamma (shift de recorrência + assintótica): com
 * argumento exato (dz=0) a cota só de derivada mentia (medido: ψ(-1/2)
 * errava 8.2e-16 com bound 8.1e-18). */
/**
 * @details Calcula a cota de erro de polygamma(0, z) por derivada (trigamma), com piso de acumulação do digamma.
 * @param second Trilha avaliada do argumento z.
 * @param value Valor digitizado de polygamma(0, z).
 * @return Passo avaliado com cota por derivada, ou recusa quando um intervalo contém polo de Γ.
 * @note Polo de Γ no intervalo devolve recusa nomeada.
 */
NumvStep numv_fn_2arg_polygamma_bound(const NumvTrack& first, const NumvTrack& second,
                                       double value) {
  // [C-F15] Cota por derivada para ψ_m(z): d/dz ψ_m(z) = ψ_{m+1}(z) (não trigamma
  // salvo m=0). Piso maior que o de digamma: recorrência + assintótica de ordem m
  // acumula mais arredondamentos.
  const double z = second.approx_value;
  const double dz = second.approx_error;
  if (std::ceil(z - dz) <= 0.0 && std::ceil(z - dz) <= z + dz)
    return numv_step_fail(NumvRefusal::UnsupportedForm);  // polo de Γ no intervalo
  const int order = static_cast<int>(first.approx_value);
  if (order < 0 || order > 10) return numv_step_fail(NumvRefusal::UnsupportedForm);
  const auto deriv = num_detail::polygamma_real(order + 1, z);
  if (!deriv) return numv_step_fail(NumvRefusal::UnsupportedForm);
  NumvTrack out;
  out.exact_ok = false;
  out.approx_ok = true;
  out.approx_value = value;
  out.approx_error = std::max(std::fabs(*deriv) * dz + machine_eps() * std::fabs(value),
                              (order == 0 ? 16.0 : 64.0) * machine_eps() *
                                  (1.0 + std::fabs(value)));
  out.method = "folha_digitada_2arg";
  return numv_step_ok(out);
}

/* Pisos de ζ′ (EM/reflexão, ~40 operações com cancelamento parcial: ζ′(0)
 * difere 54 ulps da referência). k=2: piso de TRUNCAMENTO assintótico da EM2
 * (medido, ESTIMADO — N=60/M=12: ~1e-8 em s<1, ~1e-11 em s>=2; fator 10
 * de margem). Perto do polo a derivada k amplifica por |ζ^{(k+1)}| ~ k!/h^{k+1}:
 * k=1 → 2/h³, k=2 → 6/h⁴. */
/**
 * @details Calcula os pisos de erro de zeta_deriv(k, s): acumulação da Euler–Maclaurin,
 * truncamento assintótico para k=2 e amplificação perto do polo.
 * @param first Trilha avaliada da ordem k.
 * @param second Trilha avaliada de s.
 * @param value Valor digitizado de zeta_deriv.
 * @param base_error Erro base já calculado.
 * @return Erro ajustado pelos pisos medidos.
 */
double numv_fn_2arg_zeta_deriv_error(const NumvTrack& first, const NumvTrack& second,
                                     double value, double base_error) {
  const double order = first.approx_value;
  // [C-F15] k>=3 (EM genérica / reflexão com Bell): piso de acumulação maior
  // (mais termos que k<=2). k=1,2 mantêm o piso histórico de 64·eps.
  const double floor_eps = order >= 3.0 ? 1024.0 : 64.0;
  double error = std::max(base_error, floor_eps * machine_eps() * (1.0 + std::fabs(value)));
  if (order >= 3.0 && second.approx_value < 0.0) {
    // Reflexão em s<0: os termos de Leibniz usam zeta^{(l)}(1-s) ~ l! perto de
    // s=-1 (t=2), logo o cancelamento amplifica o arredondamento de entrada por
    // ~10^2-10^3 (medido: zeta_deriv(3,-1) erra 3.5e-12 com piso de 256·eps).
    // Piso medido e conservador: 1e-9 relativo — a cota é frouxa, não mentida.
    error = std::max(error, 1e-9 * (1.0 + std::fabs(value)));
  }
  if (first.approx_value == 2.0) {
    // s<0 usa EM2 em t=1-s (reflexão): o truncamento segue t, não s.
    const double s_arg = second.approx_value >= 0.0 ? second.approx_value
                                                     : 1.0 - second.approx_value;
    const double trunc = s_arg < 1.0 ? 1e-7 : s_arg < 2.0 ? 1e-8 : s_arg < 3.0 ? 1e-10 : 0.0;
    if (trunc > 0.0) error = std::max(error, trunc * (1.0 + std::fabs(value)));
  }
  const double h = second.approx_value - 1.0;
  if (std::fabs(h) > 0.0 && std::fabs(h) < 0.01 && order >= 1.0 &&
      std::floor(order) == order) {
    // Amplificação do polo: ζ^{(k)} ~ (-1)^k k!/h^{k+1}, logo a quantização do
    // argumento amplifica por |ζ^{(k+1)}| ~ (k+1)! / h^{k+2} (k=1: 2, k=2: 6).
    double factorial = 1.0;
    for (int i = 2; i <= static_cast<int>(order) + 1; ++i) factorial *= static_cast<double>(i);
    error = std::max(error, factorial * machine_eps() * (1.0 + std::fabs(second.approx_value)) /
                                std::pow(std::fabs(h), order + 2.0));
  }
  return error;
}

NumvStep numv_evaluate_fn_2arg(const Expression& node, NumvContext& ctx, FnKind kind) {
      if (kind == FnKind::Beta || kind == FnKind::Binomial || kind == FnKind::ZetaDeriv ||
          kind == FnKind::PolyGamma || kind == FnKind::BesselJ || kind == FnKind::BesselY) {
        const NumvStep first = numv_evaluate_node(ast_arg_at(node, 0), ctx);
        if (!first.ok) return first;
        const NumvStep second = numv_evaluate_node(ast_arg_at(node, 1), ctx);
        if (!second.ok) return second;
        if (first.track.complex_ok || second.track.complex_ok || !first.track.approx_ok ||
            !second.track.approx_ok)
          return numv_step_fail(NumvRefusal::UnsupportedForm);
        const num_detail::FnDigitization digitized =
            num_detail::fn_double_2arg(kind, first.track.approx_value, second.track.approx_value);
        if (digitized.status == num_detail::FnDigitization::Status::Unsupported) {
          const std::string_view name = fn_kind_name(node.fn_kind());
          return numv_step_fail(NumvRefusal::FunctionOutsideRoute,
                                name.empty() ? nullptr : name.data());
        }
        if (digitized.status == num_detail::FnDigitization::Status::DomainError)
          return numv_step_fail(NumvRefusal::UnsupportedForm);
        switch (kind) {
          case FnKind::Beta:
            return numv_fn_2arg_beta_bound(first.track, second.track, digitized.value);
          case FnKind::PolyGamma:
            return numv_fn_2arg_polygamma_bound(first.track, second.track, digitized.value);
          case FnKind::ZetaDeriv: {
            NumvTrack out;
            out.exact_ok = false;
            out.approx_ok = true;
            out.approx_value = digitized.value;
            out.approx_error = std::max(first.track.approx_error, second.track.approx_error) +
                                machine_eps() * (1.0 + std::fabs(digitized.value));
            out.approx_error = numv_fn_2arg_zeta_deriv_error(first.track, second.track,
                                                            digitized.value, out.approx_error);
            out.method = "folha_digitada_2arg";
            return numv_step_ok(out);
          }
          case FnKind::Binomial:
          case FnKind::BesselJ:
          case FnKind::BesselY: {
            NumvTrack out;
            out.exact_ok = false;
            out.approx_ok = true;
            out.approx_value = digitized.value;
            out.approx_error = std::max(first.track.approx_error, second.track.approx_error) +
                                machine_eps() * (1.0 + std::fabs(digitized.value));
            out.method = "folha_digitada_2arg";
            return numv_step_ok(out);
          }
          // Demais FnKind: inatingiveis aqui (guarda acima filtra para os 4
          // kinds digitizaveis em dois doubles); listados para exaustividade.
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
          case FnKind::LambertW:
          case FnKind::LambertWm1:
          
          default:
            break;  // inatingivel: kind filtrado na guarda acima
        
        }
      }
      const std::string_view name = fn_kind_name(node.fn_kind());
      return numv_step_fail(NumvRefusal::FunctionOutsideRoute, name.empty() ? nullptr : name.data());
}

/* exp de argumento complexo por Euler: exp(re + i·im) = e^re·(cos im + i·sin im).
 * Cota: |d exp(z)/dz| = |exp(z)| ⇒ Δy ≤ |y|·(δ_z + ε). */
/**
 * @details Avalia exp de argumento complexo por Euler: e^re·(cos im + i·sin im), com cota |d exp(z)/dz| = |exp(z)|.
 * @param arg_track Trilha do argumento complexo.
 * @return Passo avaliado no complexo, ou recusa quando a magnitude excede double.
 */
NumvStep numv_fn_exp_complex(const NumvTrack& arg_track) {
  const double magnitude = std::exp(arg_track.approx_re);
  if (!std::isfinite(magnitude))
    return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
  const double out_re = magnitude * std::cos(arg_track.approx_im);
  const double out_im = magnitude * std::sin(arg_track.approx_im);
  if (!std::isfinite(out_re) || !std::isfinite(out_im))
    return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
  const double error = magnitude * (arg_track.complex_error + machine_eps());
  return numv_step_ok(numv_complex_track(out_re, out_im, 0.0, error, "exp_complexo_euler"));
}

/* Erro digitizado a partir da cota por derivada (fn_error_bound): legacy, salto
 * (floor/sign) ou lipschitz. */
/**
 * @details Calcula o erro digitizado a partir da cota por derivada (fn_error_bound): legacy, salto (floor/sign) ou lipschitz.
 * @param fb Cota por derivada do kind.
 * @param arg_track Trilha do argumento.
 * @param value Valor digitizado.
 * @return Erro propagado segundo o regime da cota.
 */
double numv_fn_digitized_error(const FnErrorBound& fb, const NumvTrack& arg_track,
                               double value) {
  if (fb.legacy)
    return machine_eps() * std::fabs(value) +
           arg_track.approx_error * (1.0 + std::fabs(value));
  if (fb.step)  // salto (floor/sign) dentro do intervalo: o valor verdadeiro difere em ≤ 1.
    return 1.0 + machine_eps() * std::fabs(value);
  return machine_eps() * std::fabs(value) + fb.lipschitz * arg_track.approx_error;
}

/* Piso de acumulação por espécie (digitização por SOMA): só Zeta e HarmonicNumber
 * têm piso medido; os demais kinds não têm ajuste aqui. */
/**
 * @details Aplica os pisos de acumulação de arredondamento por espécie (digitização por soma):
 * só Zeta e HarmonicNumber têm piso medido; os demais kinds não têm ajuste.
 * @param kind Espécie da função.
 * @param arg_track Trilha do argumento.
 * @param value Valor digitizado.
 * @param current_error Erro atual.
 * @return Erro ajustado pelo piso da espécie, quando há.
 */
double numv_fn_accumulation_floor(FnKind kind, const NumvTrack& arg_track, double value,
                                  double current_error) {
  switch (kind) {
    case FnKind::Zeta: {
      double error = std::max(current_error, 32.0 * machine_eps() * (1.0 + std::fabs(value)));
      /* Perto do polo a quantização do argumento double amplifica por |ζ′(s)| ~ 1/h²
       * (medido: ζ(1+1e-6) difere 8e-5 do decimal — é o double, não a fórmula).
       * Cota honesta inclui a propagação; effective_digits cai em vez de mentir. */
      if (const double h = arg_track.approx_value - 1.0;
          std::fabs(h) > 0.0 && std::fabs(h) < 0.01)
        error = std::max(error, 2.0 * machine_eps() * (1.0 + std::fabs(arg_track.approx_value)) /
                                    (h * h));
      return error;
    }
    case FnKind::HarmonicNumber:
      return std::max(current_error,
                      (arg_track.approx_value + 2.0) * machine_eps() * (1.0 + std::fabs(value)));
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
    case FnKind::Binomial:
    case FnKind::PolyGamma:
    case FnKind::Beta:
    case FnKind::Si:
    case FnKind::Ei:
    case FnKind::LambertW:
    case FnKind::LambertWm1:
    case FnKind::ZetaDeriv:
    
    default:
      return current_error;  // demais espécies: sem piso de acumulação medido
  
  }
}

/* Transcendentes complexas no RAMO PRINCIPAL (std::complex: log/asin/acos/atan com
 * cortes nos eixos negativos, sin/cos/sinh/cosh/tan/tanh analíticos).
 * Antes, todo Fn com argumento complexo que não Exp caía em UnsupportedForm —
 * numv(cos(I)), numv(log(-1)), numv(arcsin(2)) recusavam o que N[] avalia.
 * Cota conservadora |f(z+d)-f(z)| <= (2+|f|)*d + eps*(1+|f|): superestima longe
 * de singularidades (eff menor, honesta) e as guardas recusam discos que tocam
 * polo/ponto de ramificação (log: 0; tan: cos z = 0; asin/acos: z = ±1;
 * atan: z = ±i), onde a derivada é ilimitada. erf por série de Taylor só até
 * |z| <= 3.5 com convergência verificada; fora disso, ausência nomeada. */
NumvStep numv_fn_complex_1arg(FnKind kind, double re, double im, double err) {
  using C = std::complex<double>;
  const C z{re, im};
  const double radius = std::hypot(re, im);
  if (kind == FnKind::Log && !(radius - err > 0.0))
    return numv_step_fail(NumvRefusal::UnsupportedForm);   // disco toca 0
  if (kind == FnKind::Tan && std::abs(std::cos(z)) <= err)
    return numv_step_fail(NumvRefusal::UnsupportedForm);   // polo de tan no disco
  if ((kind == FnKind::ArcSin || kind == FnKind::ArcCos) && std::abs(z * z - 1.0) <= err)
    return numv_step_fail(NumvRefusal::UnsupportedForm);   // ponto de ramificação ±1
  if (kind == FnKind::ArcTan && std::abs(z * z + 1.0) <= err)
    return numv_step_fail(NumvRefusal::UnsupportedForm);   // polo ±i
  C value{};
  if (kind == FnKind::Erf) {
    if (radius > 3.5) return numv_step_fail(NumvRefusal::UnsupportedForm);
    C term = z;  // n=0: z^(2*0+1) / 0! = z
    C sum{z};
    bool converged = false;
    for (int n = 1; n <= 200; ++n) {
      term *= z * z / static_cast<double>(n);
      const C add = term * (((n % 2 == 0) ? 1.0 : -1.0) / static_cast<double>(2 * n + 1));
      sum += add;
      if (std::abs(add) < machine_eps() * std::max(1.0, std::abs(sum))) { converged = true; break; }
    }
    if (!converged) return numv_step_fail(NumvRefusal::UnsupportedForm);
    value = sum * (2.0 / std::sqrt(std::numbers::pi_v<double>));
  } else if (im == 0.0 && kind == FnKind::ArcCosh && re < 1.0) {
    // std::acosh também inverte o sinal sobre o corte real: acosh(1/2) = +i·pi/3
    // (std: -i·acos), acosh(-2) = acosh(2) + i·pi (std: -i·pi) — medido vs N[].
    value = re >= -1.0 ? C{0.0, std::acos(re)} : C{std::acosh(-re), std::numbers::pi_v<double>};
  } else if (im == 0.0 && (kind == FnKind::ArcSin || kind == FnKind::ArcCos) &&
             std::fabs(re) > 1.0) {
    // Sobre o corte real |x|>1, std::asin/std::acos escolhem o sinal de i oposto
    // ao ramo principal do Mathematica: asin(2) = pi/2 - i*acosh(2) (std: +i),
    // acos(2) = +i*acosh(2) (std: -i) — medido contra N[]. Fora do eixo real
    // a fórmula std concorda; só a perna real precisa de correção explícita.
    const double a = std::acosh(std::fabs(re));
    if (kind == FnKind::ArcSin)
      value = re > 1.0 ? C{std::numbers::pi_v<double> / 2.0, -a} : C{-std::numbers::pi_v<double> / 2.0, a};
    else
      value = re > 1.0 ? C{0.0, a} : C{std::numbers::pi_v<double>, -a};
  } else {
    switch (kind) {
      case FnKind::Sin: value = std::sin(z); break;
      case FnKind::Cos: value = std::cos(z); break;
      case FnKind::Tan: value = std::tan(z); break;
      case FnKind::Sinh: value = std::sinh(z); break;
      case FnKind::Cosh: value = std::cosh(z); break;
      case FnKind::Tanh: value = std::tanh(z); break;
      case FnKind::Log: value = std::log(z); break;
      case FnKind::ArcSin: value = std::asin(z); break;
      case FnKind::ArcCos: value = std::acos(z); break;
      case FnKind::ArcTan: value = std::atan(z); break;
      case FnKind::ArcCosh: value = std::acosh(z); break;
      case FnKind::ArcTanh: value = std::atanh(z); break;
      // REVIEW(unhandled)[LIKELY]: complex ArcSinh is absent both from the dispatch in numv_evaluate_fn_1arg and from this switch (std::asinh(z) exists), so numv_eval(arcsinh(I)) / arcsinh of a complex argument is refused; expected an ArcSinh case with the same modulus-bound treatment.
      default: return numv_step_fail(NumvRefusal::UnsupportedForm);
    }
  }
  if (!std::isfinite(value.real()) || !std::isfinite(value.imag()))
    return numv_step_fail(NumvRefusal::MagnitudeOutsideDouble);
  double error = err * (2.0 + std::abs(value)) + machine_eps() * (1.0 + std::abs(value));
  if (kind == FnKind::Erf) error = std::max(error, 64.0 * machine_eps() * (1.0 + std::abs(value)));
  return numv_step_ok(numv_complex_track(value.real(), value.imag(), 0.0, error,
                                         "fn_complexa_ramo_principal"));
}

NumvStep numv_evaluate_fn_1arg(const Expression& node, NumvContext& ctx, FnKind kind) {
      const NumvStep arg_step = numv_evaluate_node(ast_arg_at(node, 0), ctx);
      if (!arg_step.ok) return arg_step;
      const NumvTrack& arg_track = arg_step.track;
      /* [A4] exp de argumento complexo por Euler: exp(re + i·im) = e^re·(cos im + i·sin im).
       * Cota: |d exp(z)/dz| = |exp(z)| ⇒ Δy ≤ |y|·(δ_z + ε). Demais Fn complexas seguem
       * recusa nomeada (fora desta fatia — ausência honesta, não chute). */
      if (kind == FnKind::Exp && arg_track.complex_ok)
        return numv_fn_exp_complex(arg_track);
      if (kind == FnKind::Conj) {
        if (arg_track.complex_ok)
          return numv_step_ok(numv_complex_track(arg_track.approx_re, -arg_track.approx_im,
                                                 0.0, arg_track.complex_error, "conjugado"));
        return arg_step;   // real: conjugado é o próprio valor
      }
      if (kind == FnKind::Abs && arg_track.complex_ok) {
        NumvTrack out;
        out.exact_ok = false;
        out.approx_ok = true;
        out.approx_value = std::hypot(arg_track.approx_re, arg_track.approx_im);
        out.approx_error = arg_track.complex_error + machine_eps() * out.approx_value;
        out.method = "abs_complexo";
        return numv_step_ok(out);
      }
      if (arg_track.complex_ok) {
        // Ramo principal para sin/cos/tan/sinh/cosh/tanh/log/arcsin/arccos/arctan/
        // arccosh/erf — antes só Exp era tratado; o restante é ausência honesta.
        switch (kind) {
          case FnKind::Sin: case FnKind::Cos: case FnKind::Tan: case FnKind::Sinh:
          case FnKind::Cosh: case FnKind::Tanh: case FnKind::Log: case FnKind::ArcSin:
          case FnKind::ArcCos: case FnKind::ArcTan: case FnKind::ArcCosh: case FnKind::ArcTanh: case FnKind::Erf:
            return numv_fn_complex_1arg(kind, arg_track.approx_re, arg_track.approx_im,
                                         arg_track.complex_error);
          default: break;
        }
        return numv_step_fail(NumvRefusal::UnsupportedForm);
      }
      if (!arg_track.approx_ok)
        return numv_step_fail(NumvRefusal::UnsupportedForm);
      // Reais fora do domínio REAL têm valor principal complexo: log(x<0), arcsin/
      // arccos(|x|>1), arccosh(x<1) — N[] devolve; a rota real digitize_fn recusa.
      if ((kind == FnKind::Log && arg_track.approx_value < 0.0) ||
          ((kind == FnKind::ArcSin || kind == FnKind::ArcCos) &&
           std::fabs(arg_track.approx_value) > 1.0) ||
          (kind == FnKind::ArcCosh && arg_track.approx_value < 1.0) ||
          (kind == FnKind::ArcTanh && std::fabs(arg_track.approx_value) >= 1.0))
        return numv_fn_complex_1arg(kind, arg_track.approx_value, 0.0, arg_track.approx_error);
      const num_detail::FnDigitization digitized =
          num_detail::digitize_fn(kind, arg_track.approx_value);
      switch (digitized.status) {
        case num_detail::FnDigitization::Status::Unsupported: {
          const std::string_view name = fn_kind_name(node.fn_kind());
          return numv_step_fail(NumvRefusal::FunctionOutsideRoute,
                                name.empty() ? nullptr : name.data());
        }
        case num_detail::FnDigitization::Status::DomainError:
          return numv_step_fail(NumvRefusal::UnsupportedForm);  // log<=0, |x|>1, não-finito
        case num_detail::FnDigitization::Status::Value:
          break;
      }
      /* Cota por DERIVADA sobre o intervalo de erro do argumento (fn_error_bound):
       * a cota genérica δ·(1+|f|) mentia perto de singularidades (log→0, tan→π/2,
       * asin→±1, Γ→polo) — a derivada lá é ilimitada, não 1+|f|. Intervalo que toca
       * singularidade ⇒ ausência nomeada em vez de bound falso. */
      const FnErrorBound fb = fn_error_bound(kind, arg_track.approx_value, arg_track.approx_error);
      if (fb.refuse) return numv_step_fail(NumvRefusal::UnsupportedForm);
      NumvTrack out;
      out.exact_ok = false;
      out.approx_ok = true;
      out.approx_value = digitized.value;
      out.approx_error = numv_fn_digitized_error(fb, arg_track, digitized.value);
      /* Digitização por SOMA (ζ via Euler–Maclaurin com ~30 operações; H(n)
       * soma direta de n parcelas): o arredondamento ACUMULADO excede
       * eps·|valor| (medido: ζ(3) difere 2 ulps da referência). Piso honesto
       * de acumulação — sem ele a cota mentiria por fator ~2. */
      out.approx_error = numv_fn_accumulation_floor(kind, arg_track, digitized.value,
                                                    out.approx_error);
      out.method = "fn_digitizada";
      return numv_step_ok(out);
}

NumvStep numv_evaluate_fn(const Expression& node, NumvContext& ctx) {
  const auto kind = node.try_fn_kind();
  const bool builtin = kind.has_value() && node.node()->fn_payload_ref().identity.empty();
  if (builtin && kind && ast_arg_count(node) == 2u) return numv_evaluate_fn_2arg(node, ctx, *kind);
      if (!builtin || ast_arg_count(node) != 1u || !kind || *kind == FnKind::None) {
        const std::string_view name = fn_kind_name(node.fn_kind());
        return numv_step_fail(NumvRefusal::FunctionOutsideRoute,
                              name.empty() ? nullptr : name.data());
      }
  return numv_evaluate_fn_1arg(node, ctx, *kind);
}

NumvStep numv_evaluate_node(const Expression& node, NumvContext& ctx) {
  if (node.is_null()) return numv_step_fail(NumvRefusal::UnsupportedForm);
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (node.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(node.type().subtype)) {
        case AlgebraicNodeType::Add:
          return numv_fold_children('+', node.args(), ctx);
        case AlgebraicNodeType::Mul:
          return numv_fold_children('*', node.args(), ctx);
        case AlgebraicNodeType::Pow: return numv_evaluate_pow(node, ctx);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(node.type().subtype)) {
        case NumericNodeType::Complex: return numv_evaluate_complex(node, ctx);
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          /* Folhas (Rational/Numeric/Constant/Symbol) são decididas por quem as POSSUI — o dispatch
           * acima cobre só os operadores do homomorfismo; qualquer outra forma segue ausência nomeada. */
          return numv_leaf(node, ctx);
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(node.type().subtype)) {
        case FunctionalNodeType::Fn: return numv_evaluate_fn(node, ctx);
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(node.type().subtype)) {
        case AtomicNodeType::Constant:
        case AtomicNodeType::Symbol:
          /* Folhas (Rational/Numeric/Constant/Symbol) são decididas por quem as POSSUI — o dispatch
           * acima cobre só os operadores do homomorfismo; qualquer outra forma segue ausência nomeada. */
          return numv_leaf(node, ctx);
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(node.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(node.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(node.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(node.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(node.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return numv_step_fail(NumvRefusal::UnsupportedForm);
}

}  // namespace

NumvEvaluated numv_eval(const Expression& root, long long requested_digits,
                        const std::vector<Replacement>* bindings) {
  if (requested_digits <= 0) return numv_refuse_eval(NumvRefusal::InvalidDigitsRequest);
  NumvContext ctx;
  ctx.digits = requested_digits;
  ctx.bindings = bindings;
  const NumvStep evaluated = numv_evaluate_node(root, ctx);
  if (!evaluated.ok) return numv_refuse_eval(evaluated.refusal, evaluated.fn_name);
  return numv_assemble(requested_digits, evaluated.track);
}

}  // namespace symmath
