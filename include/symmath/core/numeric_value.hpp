// Valor APROXIMADO — a única porta de entrada de ponto flutuante no projeto.
// [PAYLOAD] formato do mundo aproximado NA AST (ilha D29). Dono de número operável:
// core/numeric_core.hpp [FACADE] — ver docs/api_map.md.
//
// Tensão registrada (D29): o núcleo deste CAS é EXATO por decisão (racionais arbitrários, comparação
// exata, sem arrendondamento silencioso). Um calculador, porém, precisa mostrar `0.5` e medir erro —
// então o aproximado existe, mas como TIPO DISTINTO e opt-in, não como mistura dentro de `Rational`.
//
// Regras que mantêm a fronteira honesta:
//   * conversão é sempre EXPLÍCITA: nada de `double` virando expressão implicitamente;
//   * comparações levam tolerância explícita — `==` entre dois `Numeric` seria mentira, pois
//     0.1 + 0.2 != 0.3 em binário;
//   * `Numeric` nunca entra em operação exata: quem tentar recebe motivo estruturado, não resultado
//     contaminado.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/machine_precision.hpp"   // PONTO ÚNICO da precisão: defaults derivados da config

#include <cmath>
#include <cstddef>
#include <limits>
/* [PORT-Msvc] to_string() devolve std::string, mas o cabecalso so includia <string_view>: sob MSVC
 * (que nao traz <string> transitivamente por <string_view>) a superficie publica nao compilava —
 * medido: error C2039 'string': nao é um membro de 'std'. Declaração exige a declaração. */
#include <string>
#include <string_view>

namespace symmath {

class Numeric {
 public:
  /**
   * @details Cria o valor aproximado zero.
   */
  SYMMATH_API Numeric() = default;                                    // zero
  /**
   * @details Cria um valor aproximado a partir de um double.
   * @param value Valor inicial.
   */
  SYMMATH_API explicit Numeric(double value) : value_(value) {}       // sem conversão implícita a partir de double

  /**
   * @details Retorna o valor double interno.
   * @return Valor aproximado.
   */
  SYMMATH_API double value() const { return value_; }
  /**
   * @details Testa se o valor é zero.
   * @return true quando value_ é 0.0.
   */
  SYMMATH_API bool is_zero() const { return value_ == 0.0; }
  /**
   * @details Testa se o valor é finito.
   * @return true quando não é infinito nem NaN.
   */
  SYMMATH_API bool is_finite() const { return std::isfinite(value_); }

  /**
   * @details Testa igualdade aproximada com tolerância nomeada.
   * @param other Valor comparado.
   * @param tolerance Tolerância máxima.
   * @return true quando a diferença é no máximo a tolerância.
   */
  SYMMATH_API bool approximately_equal(Numeric other,
                                       double tolerance = machine_default_tolerance()) const {
    return std::fabs(value_ - other.value_) <= tolerance;
  }
  /**
   * @details Compara dois valores aproximados com tolerância.
   * @param other Valor comparado.
   * @param tolerance Tolerância de igualdade.
   * @return 0 dentro da tolerância; -1 ou +1 fora dela.
   */
  SYMMATH_API int compare(Numeric other, double tolerance = machine_default_tolerance()) const {
    const double difference = value_ - other.value_;
    if (std::fabs(difference) <= tolerance) return 0;
    return difference < 0 ? -1 : 1;
  }

  /**
   * @details Soma dois valores aproximados propagando NaN e infinito.
   * @param other Somando.
   * @return Soma aproximada.
   */
  SYMMATH_API Numeric operator+(Numeric other) const { return Numeric{value_ + other.value_}; }
  /**
   * @details Subtrai um valor aproximado propagando NaN e infinito.
   * @param other Subtraendo.
   * @return Diferença aproximada.
   */
  SYMMATH_API Numeric operator-(Numeric other) const { return Numeric{value_ - other.value_}; }
  /**
   * @details Multiplica dois valores aproximados propagando NaN e infinito.
   * @param other Fator.
   * @return Produto aproximado.
   */
  SYMMATH_API Numeric operator*(Numeric other) const { return Numeric{value_ * other.value_}; }
  /**
   * @details Divide por um valor aproximado propagando NaN e infinito.
   * @param other Divisor.
   * @return Razão aproximada.
   */
  SYMMATH_API Numeric operator/(Numeric other) const { return Numeric{value_ / other.value_}; }

  /**
   * @details Formata o valor decimal com casas decimais controladas.
   * @param decimals Casas decimais.
   * @return Texto decimal; vazio quando a formatação falha.
   */
  SYMMATH_API std::string to_string(unsigned decimals = 6) const;

 private:
  double value_ = 0.0;
};

// Constantes legíveis em vez de números mágicos espalhados.
// kDefaultTolerance permanece como o valor do MUNDO DE REFERÊNCIA (binary64) para compatibilidade;
// quem consulta tolerância EFETIVA usa machine_default_tolerance() (config viva — ponto único).
inline constexpr double kDefaultTolerance = 1e-12;
inline constexpr double kDisplayDecimals = 6;
/* [PORT-Msvc] Casas decimais como INTEIRO: to_string(unsigned) recebe um inteiro, e passar a constante
 * double disparava C4244 (possível perda) — sob /WX isso derruba o build. A constante double fica por
 * compatibilidade; quem formata usa esta, sem conversão silenciosa em lugar nenhum. */
inline constexpr unsigned kDisplayDecimalPlaces = 6u;

}  // namespace symmath
