// Identificador atômico — token de nome SEM alocação própria.
//
// Por que buffer fixo em vez de std::string: um símbolo é o tipo mais frequente da árvore, e cada
// std::string carrega ponteiro/capacidade/tamanho além do SSO — na prática, uma alocação por nome
// longo e uma estrutura 2× maior para nomes curtos. Aqui o nome vive DENTRO do objeto: determinismo
// de alocação (nada de heap para nomes comuns) e tamanho previsível, que é o que importa em MCU.
//
// O limite é EXPLÍCITO e RECUSADO: nome acima de `max_length()` lança em vez de truncar. Truncamento
// silencioso é exatamente a armadilha vista em CAS embarcados de calculadora, onde `char[10]`
// recebia strcpy sem verificação — aqui a construção falha alto e claro.
//
// Identidade: dois identificadores são iguais quando texto E procedência coincidem; `#` pertence ao
// gerador (D18), então nomes de usuário não podem contê-lo.
#pragma once
#include "symmath/core/api.hpp"

#include <cstdint>
#include <functional>
#include <iosfwd>
#include <string_view>

namespace symmath {

class Identifier {
 public:
  // Procedência do nome: distingue quem ESCREVEU o símbolo de quem o GEROU (renomeação alfa, C#N).
  enum class Origin { User, Generated };

  // Comprimento máximo ACEITADO (sem contar o terminador). Escolhido pequeno de propósito: o objetivo
  // é tornar visível o custo por nó, não acomodar nomes descritivos.
  static constexpr std::uint16_t max_length = 31;

  /**
   * @details Cria um identificador vazio.
   */
  SYMMATH_API Identifier() = default;

  /**
   * @details Cria um identificador a partir de texto e procedência.
   * @param text Texto do nome.
   * @param origin Procedência, usuário por padrão.
   * @note Recusa via trap se exceder max_length ou, para usuário, contiver '#'.
   */
  SYMMATH_API Identifier(std::string_view text, Origin origin = Origin::User);

  /**
   * @details Testa se o identificador está vazio.
   * @return true quando o comprimento é zero.
   */
  SYMMATH_API bool empty() const;
  /**
   * @details Retorna a procedência do identificador.
   * @return Origem do nome.
   */
  SYMMATH_API Origin origin() const;
  /**
   * @details Testa se o identificador foi gerado.
   * @return true quando a procedência é Generated.
   */
  SYMMATH_API bool generated() const;
  /**
   * @details Retorna o comprimento do texto.
   * @return Número de caracteres, sem o terminador.
   */
  SYMMATH_API std::uint16_t length() const;

  /**
   * @details Retorna uma visão sem cópia do texto.
   * @return string_view sobre o buffer interno.
   */
  SYMMATH_API std::string_view text() const;
  /**
   * @details Retorna o texto como C-string.
   * @return Ponteiro para o buffer interno, sempre terminado em '\0'.
   */
  SYMMATH_API const char* data() const;

  /**
   * @details Testa igualdade de texto e procedência.
   * @param a Primeiro identificador.
   * @param b Segundo identificador.
   * @return true quando texto e origem coincidem.
   */
  SYMMATH_API friend bool operator==(const Identifier& a, const Identifier& b);
  /**
   * @details Testa desigualdade de texto ou procedência.
   * @param a Primeiro identificador.
   * @param b Segundo identificador.
   * @return true quando não são iguais.
   */
  SYMMATH_API friend bool operator!=(const Identifier& a, const Identifier& b);
  /**
   * @details Ordena identificadores por texto e, em empate, por procedência.
   * @param a Primeiro identificador.
   * @param b Segundo identificador.
   * @return true quando a precede b.
   */
  SYMMATH_API friend bool operator<(const Identifier& a, const Identifier& b);

 private:
  char data_[max_length + 1]{};      // termina em '\0' mesmo vazio
  std::uint16_t length_ = 0;
  Origin origin_ = Origin::User;
};;

/**
 * @details Retorna o texto diagnóstico do identificador.
 * @param id Identificador consultado.
 * @return Visão do texto; nunca consumido semanticamente.
 */
SYMMATH_API std::string_view identifier_text(const Identifier& id);

}  // namespace symmath

namespace std {
template <>
struct hash<symmath::Identifier> {
  /**
   * @details Calcula o hash de um Identifier.
   * @param id Identificador hasheado.
   * @return Valor de hash derivado de comprimento, procedência e texto.
   */
  SYMMATH_API std::size_t operator()(const symmath::Identifier& id) const noexcept;
};;
}  // namespace std
