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
#include "symmath/numeric/transcendent.hpp"

#include "symmath/core/constants.hpp"          // is_constant_named(pi()/euler())
#include "symmath/core/machine_precision.hpp"  // config única de precisão (consultada, nunca hardcoded)

#include <algorithm>
#include <cmath>

namespace symmath {

const char* transcendent_refusal_name(TranscendentRefusal refusal) {
  switch (refusal) {
    case TranscendentRefusal::ComposedDeferred: return "composed_transcendent_deferred";
    case TranscendentRefusal::InvalidDigitsRequest: return "digits_invalid_request";
  }
  return "?";
}

namespace {

// Fração p/q com q > 0 sempre normalizado (gcd aplicado; sinal mora no numerador).
struct Frac {
  Integer num{0};
  Integer den{1};
};

Frac make_frac(Integer num, Integer den) {
  if (den.is_negative()) { num = -num; den = -den; }
  const Integer g = igcd(num.abs(), den);   // gcd(0,x)=x; denominadores nunca são zero aqui
  if (!g.is_zero()) { num = num / g; den = den / g; }
  return Frac{num, den};
}

Frac frac_of(long long value) { return Frac{Integer(value), Integer(1)}; }

Frac fadd(const Frac& a, const Frac& b) {
  return make_frac(a.num * b.den + b.num * a.den, a.den * b.den);
}

Frac fsub(const Frac& a, const Frac& b) {
  return make_frac(a.num * b.den - b.num * a.den, a.den * b.den);
}

Frac fmul(const Frac& a, const Frac& b) {
  return make_frac(a.num * b.num, a.den * b.den);
}

Integer pow2(int exponent) { return Integer(2).pow(static_cast<unsigned>(exponent)); }

// Converte Integer em double sem passar por long long: corta os bits altos (top < 2^53, exato em
// double) e soma o resíduo escalarado. Perda relativa ~1 ulp — SUFICIENTE porque este caminho só
// reporta COTAS de erro, nunca publica dígitos do valor.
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

double frac_to_double(const Integer& num, const Integer& den) {
  if (num.is_zero()) return 0.0;
  return int_to_double(num) / int_to_double(den);
}

double frac_to_double(const Frac& f) { return frac_to_double(f.num, f.den); }

// arctan(1/x) truncado na soglia 10^-scale. Série ALTERNANTE decrescente (Leibniz): ao parar,
// *tail recebe o PRIMEIRO termo não somado e |série−truncada| < |tail| (critério de Leibniz).
Frac arctan_inverse(long long x, unsigned scale, Frac* tail) {
  const Integer ten_scale = Integer(10).pow(scale);
  const Integer base(x);
  Frac sum = frac_of(0);
  for (unsigned k = 0;; ++k) {
    const Integer xp = base.pow(2 * k + 1);
    const Integer den = xp * Integer(static_cast<long long>(2 * k + 1));
    Frac term{(k % 2 == 0) ? Integer(1) : Integer(-1), den};
    if (term.num.abs() * ten_scale < term.den) {   // |term| < 10^-scale ⇒ para (resto < |term|)
      *tail = term;
      break;
    }
    sum = fadd(sum, term);
  }
  return sum;
}

// e = soma_k 1/k!: devolve a soma truncada; *bound = cota rigorosa do resto (geométrica:
// rest < u·(k+1)/k com u = 1/k! o primeiro termo omitido — razões subsequentes ≤ 1/(k+1)).
Frac exp_series(unsigned scale, Frac* bound) {
  const Integer ten_scale = Integer(10).pow(scale);
  Frac sum = frac_of(1);            // termo k=0: 1
  Integer factorial(1);             // k! corrente
  unsigned k = 1;                   // índice do candidato a próximo termo
  for (;;) {
    factorial = factorial * Integer(static_cast<long long>(k));
    Frac term{Integer(1), factorial};           // 1/k!
    if (term.num * ten_scale < term.den) {      // 1/k! < 10^-scale ⇒ primeiro omitido é u = 1/k!
      *bound = make_frac(term.num * Integer(static_cast<long long>(k + 1)),
                         term.den * Integer(static_cast<long long>(k)));
      break;
    }
    sum = fadd(sum, term);
    ++k;
  }
  return sum;
}

// Arredondamento binário CORRETO (round-nearest) de uma fração positiva p/q para double,
// construído por aritmética inteira: M = round(p·2^e / q) com p/q ≈ M·2^(k−52), M ∈ [2^52, 2^53].
// Determinístico entre plataformas IEEE (ldexp exato); empates-exatos não ocorrem para pi/e
// (referência com H dígitos decimais; tie exigiria terminação binária exata — measure-zero).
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
    Frac tail_five{};
    Frac tail_239{};
    const Frac a5 = arctan_inverse(5, scale, &tail_five);
    const Frac a239 = arctan_inverse(239, scale, &tail_239);
    reference = fsub(fmul(frac_of(16), a5), fmul(frac_of(4), a239));
    truncation_bound = fadd(fmul(frac_of(16), tail_five), fmul(frac_of(4), tail_239));
    out.symbol = "pi";
    out.method = "machin_leibniz";
  } else {
    Frac bound{};
    reference = exp_series(scale, &bound);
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

}  // namespace symmath