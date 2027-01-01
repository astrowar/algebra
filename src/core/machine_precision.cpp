// Implementação do PONTO ÚNICO de precisão da máquina — ver core/machine_precision.hpp.
// Sem lock de propósito (contrato single-thread 902a475): a config é inicialização-before-use e
// readers pagam apenas uma leitura de struct trivial. Estado em escopo de namespace (zero custo
// de guard de magic-static — relevante para o alvo embarcado).
#include "symmath/core/machine_precision.hpp"

#include "symmath/core/trap.hpp"

#include <cmath>
#include <limits>

namespace symmath {

namespace {

// Tabela EXATA de potências de dez (literais compilados): evita pow() em runtime, que pode
// diferir 1 ulp dos literais e quebraria a equivalência bit-a-bit com os valores históricos.
constexpr long long kPowerExponentMin = -30;
constexpr long long kPowerExponentMax = 18;
constexpr double kDecimalPowers[] = {
    1e-30, 1e-29, 1e-28, 1e-27, 1e-26, 1e-25, 1e-24, 1e-23, 1e-22, 1e-21,  // −30..−21
    1e-20, 1e-19, 1e-18, 1e-17, 1e-16, 1e-15, 1e-14, 1e-13, 1e-12, 1e-11,  // −20..−11
    1e-10, 1e-9,  1e-8,  1e-7,  1e-6,  1e-5,  1e-4,  1e-3,  1e-2,  1e-1,   // −10..−1
    1.0,   1e1,   1e2,   1e3,   1e4,   1e5,   1e6,   1e7,   1e8,   1e9,    // 0..9
    1e10,  1e11,  1e12,  1e13,  1e14,  1e15,  1e16,  1e17,  1e18           // 10..18
};

/**
 * @details Consulta a tabela exata de potências de dez, saturando as extremidades.
 * @param exponent Expoente.
 * @return Potência de dez correspondente.
 */
double power_table_lookup(long long exponent) {
  if (exponent < kPowerExponentMin) exponent = kPowerExponentMin;
  if (exponent > kPowerExponentMax) exponent = kPowerExponentMax;
  return kDecimalPowers[static_cast<std::size_t>(exponent - kPowerExponentMin)];
}

/**
 * @details Deriva os dígitos decimais distinguíveis a partir da mantissa.
 * @param mantissa_bits Bits da mantissa.
 * @return Dígitos decimais; 16 em binary64.
 */
std::size_t derive_decimal_digits(unsigned mantissa_bits) {
  const double digits = static_cast<double>(mantissa_bits - 1) * 0.30102999566398114;  // log10(2)
  return static_cast<std::size_t>(std::floor(digits)) + 1;
}

MachinePrecision g_machine_precision = machine_precision_measure_binary64();
double g_decision_tolerance = 0.0;

}  // namespace

MachinePrecision machine_precision_measure_binary64() {
  MachinePrecision measured;
  // MEDIDO nos limites reales do host — nenhum literal solto: se a plataforma não for binary64,
  // a config reflete o que DE FATO é a máquina.
  measured.mantissa_bits = std::numeric_limits<double>::digits;               // DBL_MANT_DIG = 53
  // Campo expoente não tem macro portável: registra-se a convenção IEEE binary interchange
  // (binary64 = 11). Alvos reais declararem seu formato via machine_precision_from_ieee/set_.
  measured.exponent_bits = 11;
  measured.decimal_digits = derive_decimal_digits(measured.mantissa_bits);    // 16 em binary64
  measured.eps = std::numeric_limits<double>::epsilon();                      // ulp em 1.0
  return measured;
}

MachinePrecision machine_precision_from_ieee(unsigned mantissa_bits, unsigned exponent_bits) {
  if (mantissa_bits < 2 || mantissa_bits > 64 || exponent_bits == 0) reject("machine_precision: formato IEEE inválido");
  MachinePrecision declared;
  declared.mantissa_bits = mantissa_bits;
  declared.exponent_bits = exponent_bits;
  declared.decimal_digits = derive_decimal_digits(mantissa_bits);
  // eps = ulp em 1.0 = 2^(1−mantissa): potência de dois EXATA por ldexp (binary32 bate com
  // numeric_limits<float>::epsilon() bit-a-bit).
  declared.eps = std::ldexp(1.0, 1 - static_cast<int>(mantissa_bits));
  return declared;
}

const MachinePrecision& machine_precision() { return g_machine_precision; }

void set_machine_precision(MachinePrecision precision) {
  if (precision.mantissa_bits < 2 || precision.eps <= 0.0 || precision.decimal_digits == 0)
    reject("machine_precision: config incompleta ou degenerada");
  g_machine_precision = precision;
}

double machine_eps() { return g_machine_precision.eps; }

std::size_t machine_decimal_digits() { return g_machine_precision.decimal_digits; }

long long machine_working_digits() {
  const double digits =
      static_cast<double>(g_machine_precision.mantissa_bits - 1) * 0.30102999566398114;  // log10(2)
  return static_cast<long long>(std::floor(digits));
}

double decision_tolerance() { return g_decision_tolerance; }

void set_decision_tolerance(double tolerance) {
  g_decision_tolerance = tolerance > 0.0 ? tolerance : 0.0;
}

double machine_default_tolerance() {
  // Banda de guarda calibrada no mundo de referência: 4 dígitos abaixo da resolução distinguível
  // (binary64: 16−4 = 12 → 1e-12, exatamente o literal histórico). Máquinas menores sobem junto.
  const long long exponent = static_cast<long long>(g_machine_precision.decimal_digits) - 4;
  return power_table_lookup(-exponent);
}

double machine_power_of_ten(long long exponent) { return power_table_lookup(exponent); }

}  // namespace symmath