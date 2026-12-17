// Rational — o VALOR numérico exato do projeto: quociente de dois inteiros arbitrários normalizado.
// [PAYLOAD] domínio exato usado pelo motor de prova. Face de usuário de número:
// core/numeric_core.hpp [FACADE] — ver docs/api_map.md.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <iosfwd>

#include "symmath/core/integer.hpp"

namespace symmath {

class Rational {
 public:
  // [ROM-01 C] Construtor padrao e predicados/comparacoes fora de linha (corpos em
  // rational_value.cpp). O conjunto declarado preserva exatamente os valores retornados.
  SYMMATH_API Rational();                                    // zero = 0/1
  // [ROM-01] Membros especiais fora de linha (definidos com = default em rational_value.cpp).
  SYMMATH_API ~Rational();
  SYMMATH_API Rational(const Rational&);
  SYMMATH_API Rational(Rational&&);
  SYMMATH_API Rational& operator=(const Rational&);
  SYMMATH_API Rational& operator=(Rational&&);
  SYMMATH_API Rational(const Integer& numerator);                     // n/1
  SYMMATH_API Rational(const Integer& numerator, const Integer& denominator);

  // Conveniências para o caso comum (inteiros pequenos). Explícitas de propósito: caminhos
  // canônicos são `number()`/`rational()`, e conversão implícita esconderia numeral onde o
  // leitor espera expressão.
  SYMMATH_API explicit Rational(long long value);
  SYMMATH_API explicit Rational(long long numerator, long long denominator);

  // Acessores: agora devolvem INTEROS, não long long. Quem precisar de `long long` deve chamar
  // `to_long_long()` explicitamente e aceitar que ele LANÇA fora do intervalo — é melhor que
  // truncar em silêncio, que era exatamente o comportamento que esta decisão veio eliminar.
  SYMMATH_API const Integer& numerator() const { return numerator_; }
  SYMMATH_API const Integer& denominator() const { return denominator_; }

  SYMMATH_API bool is_zero() const;
  SYMMATH_API bool is_one() const;
  SYMMATH_API bool is_negative() const;
  SYMMATH_API bool is_integer() const;
  SYMMATH_API int sign() const;

  SYMMATH_API friend bool operator==(const Rational& a, const Rational& b);
  SYMMATH_API friend bool operator!=(const Rational& a, const Rational& b);
  // Conjunto completo, simétrico ao de Integer: ter só `<` obrigava o chamador a escrever
  // !(b < a), que é onde nascem os erros de sinal trocado.
  SYMMATH_API friend bool operator<=(const Rational& a, const Rational& b) { return !(b < a); }
  SYMMATH_API friend bool operator>(const Rational& a, const Rational& b) { return b < a; }
  SYMMATH_API friend bool operator>=(const Rational& a, const Rational& b) { return !(a < b); }

  // [ROM-01 C] Ordenacao por produto cruzado exato fora de linha (corpo em rational_value.cpp).
  SYMMATH_API friend bool operator<(const Rational& a, const Rational& b);

 private:
  Integer numerator_;
  Integer denominator_{1};
};

// MDC sobre inteiros arbitrários; mantém o nome histórico para os testes de normalização.
SYMMATH_API Integer igcd(const Integer& a, const Integer& b);

#ifdef SYMMATH_NO_IO
// Perfil embarcado: numerador/denominador ficam acessíveis; impressão é tarefa do visor.
#else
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
  SYMMATH_API std::size_t operator()(const symmath::Rational& value) const noexcept {
    return std::hash<symmath::Integer>{}(value.numerator()) ^
           (std::hash<symmath::Integer>{}(value.denominator()) << 1u);
  }
};
}  // namespace std
