// Rational — o VALOR numérico exato do projeto: quociente de dois inteiros arbitrários normalizado.
// [PAYLOAD] domínio exato usado pelo motor de prova. Face de usuário de número:
// core/numeric_core.hpp [FACADE] — ver docs/api_map.md.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <iosfwd>
#include <optional>

#include "symmath/core/integer.hpp"

namespace symmath {

class Rational {
 public:
  /**
   * @details Cria o racional zero, 0/1.
   */
  SYMMATH_API Rational();                                    // zero = 0/1
  /**
   * @details Destrói o racional.
   */
  SYMMATH_API ~Rational();
  /**
   * @details Copia um racional.
   * @param other Racional copiado.
   */
  SYMMATH_API Rational(const Rational&);
  /**
   * @details Move um racional.
   * @param other Racional movido.
   */
  SYMMATH_API Rational(Rational&&);
  /**
   * @details Atribui uma cópia de um racional.
   * @param other Racional copiado.
   * @return Referência ao destino.
   */
  SYMMATH_API Rational& operator=(const Rational&);
  /**
   * @details Atribui por movimento.
   * @param other Racional movido.
   * @return Referência ao destino.
   */
  SYMMATH_API Rational& operator=(Rational&&);
  /**
   * @details Cria o racional n/1 a partir de um Integer.
   * @param numerator Numerador.
   */
  SYMMATH_API Rational(const Integer& numerator);                     // n/1
  /**
   * @details Cria um racional normalizado a partir de numerador e denominador arbitrários.
   * @param numerator Numerador.
   * @param denominator Denominador.
   * @note Denominador zero recusa via trap; sinal vai ao numerador.
   */
  SYMMATH_API Rational(const Integer& numerator, const Integer& denominator);

  /**
   * @details Cria um racional inteiro a partir de um long long.
   * @param value Valor inteiro.
   */
  SYMMATH_API explicit Rational(long long value);
  /**
   * @details Cria um racional a partir de numerador e denominador long long.
   * @param numerator Numerador.
   * @param denominator Denominador.
   */
  SYMMATH_API explicit Rational(long long numerator, long long denominator);

  /**
   * @details Retorna o numerador normalizado.
   * @return Integer do numerador.
   */
  SYMMATH_API const Integer& numerator() const;
  /**
   * @details Retorna o denominador normalizado positivo.
   * @return Integer do denominador.
   */
  SYMMATH_API const Integer& denominator() const;

  /**
   * @details Testa se o racional é zero.
   * @return true quando o numerador é zero.
   */
  SYMMATH_API bool is_zero() const;
  /**
   * @details Testa se o racional é um.
   * @return true quando é 1/1.
   */
  SYMMATH_API bool is_one() const;
  /**
   * @details Testa se o racional é negativo.
   * @return true quando o numerador é negativo.
   */
  SYMMATH_API bool is_negative() const;
  /**
   * @details Testa se o racional é inteiro.
   * @return true quando o denominador é 1.
   */
  SYMMATH_API bool is_integer() const;
  /**
   * @details Retorna o sinal do racional.
   * @return -1, 0 ou +1.
   */
  SYMMATH_API int sign() const;

  /**
   * @details Testa igualdade numérica entre racionais.
   * @param a Primeiro racional.
   * @param b Segundo racional.
   * @return true quando os pares normalizados coincidem.
   */
  SYMMATH_API friend bool operator==(const Rational& a, const Rational& b);
  /**
   * @details Testa desigualdade numérica entre racionais.
   * @param a Primeiro racional.
   * @param b Segundo racional.
   * @return true quando os valores diferem.
   */
  SYMMATH_API friend bool operator!=(const Rational& a, const Rational& b);
  /**
   * @details Testa se a é menor ou igual a b por produto cruzado exato.
   * @param a Primeiro racional.
   * @param b Segundo racional.
   * @return true quando a <= b.
   */
  SYMMATH_API friend bool operator<=(const Rational& a, const Rational& b);
  /**
   * @details Testa se a é maior que b.
   * @param a Primeiro racional.
   * @param b Segundo racional.
   * @return true quando a > b.
   */
  SYMMATH_API friend bool operator>(const Rational& a, const Rational& b);
  /**
   * @details Testa se a é maior ou igual a b.
   * @param a Primeiro racional.
   * @param b Segundo racional.
   * @return true quando a >= b.
   */
  SYMMATH_API friend bool operator>=(const Rational& a, const Rational& b);

  /**
   * @details Testa se a é menor que b por produto cruzado exato.
   * @param a Primeiro racional.
   * @param b Segundo racional.
   * @return true quando a < b.
   */
  SYMMATH_API friend bool operator<(const Rational& a, const Rational& b);

 private:
  Integer numerator_;
  Integer denominator_{1};
};;

/**
 * @details Calcula o máximo divisor comum de dois inteiros.
 * @param a Primeiro inteiro.
 * @param b Segundo inteiro.
 * @return MDC.
 */
SYMMATH_API Integer igcd(const Integer& a, const Integer& b);

// [L-EXACT-SQRT] Raiz quadrada EXATA promovida a API pública de core (append-only): a
// implementação única continua sendo `detail::exact_sqrt` (src/internal/sqrt_detail.*);
// esta face só a expõe. Raiz existe apenas quando numerador e denominador são quadrados
// perfeitos (e o valor não é negativo). A face `std::optional` segue a decisão adotada em
// docs/PENDENCIAS.md §L; `exact_sqrt_report` carrega a MESMA recusa em forma NOMEADA
// (NegativeRadicand vs NotPerfectSquare), para quem precisa distinguir as duas ausências.
enum class ExactSqrtRefusal {
  None,              // raiz exata encontrada
  NegativeRadicand,  // valor negativo: sem raiz real (recusa, nunca zero/i silencioso)
  NotPerfectSquare   // valor não-negativo sem raiz racional (ex.: 2)
};

/**
 * @details Retorna o nome diagnóstico de um ExactSqrtRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* exact_sqrt_refusal_name(ExactSqrtRefusal refusal);

struct ExactSqrtResult {
  std::optional<Rational> root;  // presente exatamente quando refusal == None
  ExactSqrtRefusal refusal = ExactSqrtRefusal::NotPerfectSquare;
};

/**
 * @details Calcula a raiz quadrada exata de um racional, com recusa nomeada.
 * @param value Racional examinado.
 * @return Raiz exata quando existe; caso contrário root vazio e motivo nomeado.
 */
SYMMATH_API ExactSqrtResult exact_sqrt_report(const Rational& value);

/**
 * @details Calcula a raiz quadrada exata de um inteiro, com recusa nomeada.
 * @param value Inteiro examinado (promovido a Rational n/1).
 * @return Raiz exata quando existe; caso contrário root vazio e motivo nomeado.
 */
SYMMATH_API ExactSqrtResult exact_sqrt_report(const Integer& value);

/**
 * @details Calcula a raiz quadrada exata de um racional.
 * @param value Racional examinado.
 * @return Raiz exata, ou std::nullopt quando não existe (negativo ou não-quadrado-perfeito).
 */
SYMMATH_API std::optional<Rational> exact_sqrt(const Rational& value);

/**
 * @details Calcula a raiz quadrada exata de um inteiro.
 * @param value Inteiro examinado.
 * @return Raiz exata (Rational), ou std::nullopt quando não existe.
 */
SYMMATH_API std::optional<Rational> exact_sqrt(const Integer& value);

#ifdef SYMMATH_NO_IO
// Perfil embarcado: numerador/denominador ficam acessíveis; impressão é tarefa do visor.
#else
/**
 * @details Imprime o racional como inteiro ou fração.
 * @param os Stream de saída.
 * @param value Racional impresso.
 * @return O stream.
 */
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Rational& value);
#endif

}  // namespace symmath

// [ROM-02] Extern template: a instancia explicita vive em src/core/rational_value.cpp.
// A especializacao historica de vector<uint32_t> foi OMITIDA de proposito: argument type sem
// definicao do programa e uso fragil para biblioteca padrao (regra do brief, ROM-02).
extern template class std::vector<symmath::Rational>;

namespace std {
template <>
struct hash<symmath::Rational> {
  /**
   * @details Calcula o hash de um Rational.
   * @param value Racional hasheado.
   * @return Valor de hash derivado de numerador e denominador.
   */
  SYMMATH_API std::size_t operator()(const symmath::Rational& value) const noexcept;
};;
}  // namespace std
