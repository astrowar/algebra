// machine_precision.hpp — PONTO ÚNICO da PRECISÃO DA MÁQUINA (configuração explícita).
//
// Missão do dono: a precisão do mundo aproximado não pode mais estar ASSUMIDA implicitamente em
// vários pontos (tolerâncias default de recognize_rational/compare, cortes de fração contínua,
// tetos de dígitos de trabalho). Este header é a ÚNICA fonte verdade: todo consumidor que hoje
// hardcodava 1e-XX / 15 dígitos / numeric_limits<double>::epsilon passa a DERIVAR daqui, e os
// defaults REPRODUZEM EXATAMENTE o comportamento histórico do binary64 medido no host (pin de
// equivalência em tests/machine_precision_test.cpp).
//
// CONTRATO DE USO (documentar ao embedder):
//   * set_machine_precision() é INICIALIZAÇÃO-BEFORE-USE: chame antes de qualquer operação
//     numérica. Reconfiguração EM RUNTIME é responsabilidade do embedder (não há sincronização:
//     contrato single-thread 902a475 — SEM lock de propósito; readers não têm barreira).
//   * A config DECLARA a máquina-alvo (mantissa/expoente/eps); as tolerâncias efetivas são
//     DERIVADAS e consultáveis por subsistema (machine_default_tolerance(), machine_eps(), ...).
//   * Sem promotion silenciosa entre mundos: exato≠aproximado permanece lei da casa — esta config
//     governa apenas as FRONTEIRAS do mundo aproximado, nunca comparações exatas em Q.
// Ver docs/machine_precision.md (tabela dos pontos plumbed + derivações + probe ESP32-simulado).
#pragma once

#include "symmath/core/api.hpp"

#include <cstddef>

namespace symmath {

/* Descrição DECLARADA da máquina de ponto flutuante. Campos autodescritivos:
 * mantissa_bits/exponent_bits seguem o formato de troca IEEE 754 (binary64 = 53/11), o mesmo
 * vocabulário que o alvo embarcado usa para declarar seu FPU. */
struct MachinePrecision {
  unsigned mantissa_bits = 0;        // bits significativos com conta do bit implícito (binary64: 53)
  unsigned exponent_bits = 0;        // largura do campo expoente IEEE (binary64: 11)
  std::size_t decimal_digits = 0;    // dígitos decimais distinguíveis (binary64: 16)
  double eps = 0.0;                  // epsilon da máquina = ulp em 1.0 (binary64: DBL_EPSILON)
};

// Fábricas: MEDIR o host real (default do processo) ou DECLARAR um formato IEEE (binary32 →
// eps = 2^(1−mantissa) exato por ldexp; decimal_digits derivado floor((bits−1)·log10 2)+1).
SYMMATH_API MachinePrecision machine_precision_measure_binary64();
SYMMATH_API MachinePrecision machine_precision_from_ieee(unsigned mantissa_bits, unsigned exponent_bits);

// Config global única (sem lock — ver contrato acima). getter devolve referência estável até o
// próximo set_; copie se precisar reter após reconfigurar.
SYMMATH_API const MachinePrecision& machine_precision();
SYMMATH_API void set_machine_precision(MachinePrecision precision);

// ===== Consultas DERIVADAS (sempre recalculadas da config corrente; barata por chamada) ========

SYMMATH_API double machine_eps();            // == machine_precision().eps
SYMMATH_API std::size_t machine_decimal_digits();
// Dígitos decimais GARANTIDOS pela mantissa (floor((bits−1)·log10 2)): binary64 → 15. É o teto
// histórico "ilha double" que agora deriva da config (caps de effective_digits nos módulos numeric).
SYMMATH_API long long machine_working_digits();
// Tolerância default do mundo aproximado: banda de guarda de 4 dígitos ABAIXO da resolução
// (pow10(−(decimal_digits−4))); binary64 → 1e-12 EXATAMENTE o literal histórico.
SYMMATH_API double machine_default_tolerance();
// Potência de dez EXATA por tabela de literais (sem pow() em runtime: determinismo bit-a-bit
// contra os literais pré-plumbing). Exponentes fora de [−30, +18] saturam nas extremidades.
SYMMATH_API double machine_power_of_ten(long long exponent);

}  // namespace symmath