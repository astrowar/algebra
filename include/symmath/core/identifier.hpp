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

  SYMMATH_API Identifier() = default;

  // Lança (via core/trap.hpp) se o texto exceder max_length oucontiver o marcador do gerador.
  SYMMATH_API Identifier(std::string_view text, Origin origin = Origin::User);

  SYMMATH_API bool empty() const;
  SYMMATH_API Origin origin() const;
  SYMMATH_API bool generated() const;
  SYMMATH_API std::uint16_t length() const;

  // Visões sem cópia: nada aqui aloca, logo nada aqui depende de heap.
  SYMMATH_API std::string_view text() const;
  SYMMATH_API const char* data() const;        // sempre terminado em '\0'

  SYMMATH_API friend bool operator==(const Identifier& a, const Identifier& b);
  SYMMATH_API friend bool operator!=(const Identifier& a, const Identifier& b);
  SYMMATH_API friend bool operator<(const Identifier& a, const Identifier& b);

 private:
  char data_[max_length + 1]{};      // termina em '\0' mesmo vazio
  std::uint16_t length_ = 0;
  Origin origin_ = Origin::User;
};;

// Nome diagnosticável (nunca consumido semanticamente).
SYMMATH_API std::string_view identifier_text(const Identifier& id);

}  // namespace symmath

namespace std {
template <>
struct hash<symmath::Identifier> {
  SYMMATH_API std::size_t operator()(const symmath::Identifier& id) const noexcept;
};;
}  // namespace std
