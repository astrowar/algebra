// Valor APROXIMADO — a única porta de entrada de ponto flutuante no projeto.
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

#include <cmath>
#include <cstddef>
#include <limits>
#include <string_view>

namespace symmath {

class Numeric {
 public:
  Numeric() = default;                                    // zero
  explicit Numeric(double value) : value_(value) {}       // sem conversão implícita a partir de double

  double value() const { return value_; }
  bool is_zero() const { return value_ == 0.0; }
  bool is_finite() const { return std::isfinite(value_); }

  // Comparação exige tolerância nomeada: esconder epsilon atrás de operator== é exatamente o erro
  // que este tipo evita ao não oferecer operator==.
  bool approximately_equal(Numeric other, double tolerance = 1e-12) const {
    return std::fabs(value_ - other.value_) <= tolerance;
  }
  int compare(Numeric other, double tolerance = 1e-12) const {
    const double difference = value_ - other.value_;
    if (std::fabs(difference) <= tolerance) return 0;
    return difference < 0 ? -1 : 1;
  }

  // Aritmética propagando NaN/Inf de forma previsível (IEEE já faz; explicitamos para leitura).
  Numeric operator+(Numeric other) const { return Numeric{value_ + other.value_}; }
  Numeric operator-(Numeric other) const { return Numeric{value_ - other.value_}; }
  Numeric operator*(Numeric other) const { return Numeric{value_ * other.value_}; }
  Numeric operator/(Numeric other) const { return Numeric{value_ / other.value_}; }

  // Impressão decimal controlada: casas decimais são parâmetro, não detalhe escondido.
  std::string to_string(unsigned decimals = 6) const;

 private:
  double value_ = 0.0;
};

// Constantes legíveis em vez de números mágicos espalhados.
inline constexpr double kDefaultTolerance = 1e-12;
inline constexpr double kDisplayDecimals = 6;

}  // namespace symmath