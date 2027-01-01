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

/**
 * @details Mede a precisão do double do host real.
 * @return Configuração medida do host.
 */
SYMMATH_API MachinePrecision machine_precision_measure_binary64();
/**
 * @details Declara uma precisão de formato IEEE.
 * @param mantissa_bits Bits da mantissa.
 * @param exponent_bits Bits do expoente.
 * @return Configuração declarada.
 * @note Formato inválido recusa via trap.
 */
SYMMATH_API MachinePrecision machine_precision_from_ieee(unsigned mantissa_bits, unsigned exponent_bits);

/**
 * @details Retorna a configuração global de precisão.
 * @return Referência estável até o próximo set.
 */
SYMMATH_API const MachinePrecision& machine_precision();
/**
 * @details Define a configuração global de precisão.
 * @param precision Nova configuração.
 * @note Configuração incompleta recusa via trap; chamar antes do uso.
 */
SYMMATH_API void set_machine_precision(MachinePrecision precision);

// ===== Consultas DERIVADAS (sempre recalculadas da config corrente; barata por chamada) ========

/**
 * @details Retorna o epsilon da máquina da configuração corrente.
 * @return Epsilon da máquina.
 */
SYMMATH_API double machine_eps();            // == machine_precision().eps
/**
 * @details Retorna os dígitos decimais distinguíveis da configuração.
 * @return Número de dígitos decimais.
 */
SYMMATH_API std::size_t machine_decimal_digits();
/**
 * @details Retorna os dígitos decimais garantidos pela mantissa.
 * @return Dígitos garantidos; 15 em binary64.
 */
SYMMATH_API long long machine_working_digits();
/**
 * @details Retorna a tolerância default do mundo aproximado derivada da configuração.
 * @return Tolerância; 1e-12 em binary64.
 */
SYMMATH_API double machine_default_tolerance();
/**
 * @details Tolerancia global EXPLICITA de decisao (override do embedder/sessao).
 * @return Tolerancia explicita, ou 0.0 quando nao definida (o consumidor usa
 *         machine_default_tolerance()). Configuracao em runtime, single-thread,
 *         mesmo contrato de set_machine_precision().
 */
SYMMATH_API double decision_tolerance();
/**
 * @details Define/limpa a tolerancia global de decisao (0.0 ou negativo limpa).
 * @param tolerance Epsilon absoluto de decisao na camada aproximada.
 */
SYMMATH_API void set_decision_tolerance(double tolerance);
/**
 * @details Retorna potência de dez exata por tabela de literais.
 * @param exponent Expoente.
 * @return Potência de dez; expoentes fora de [-30, +18] saturam.
 */
SYMMATH_API double machine_power_of_ten(long long exponent);

}  // namespace symmath