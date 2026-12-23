// Identifier: cópia do texto para o buffer fixo, com recusa explícita do que não cabe.
#include "symmath/core/identifier.hpp"

#include <cstring>

#include "symmath/core/trap.hpp"

namespace symmath {

Identifier::Identifier(std::string_view text, Origin origin) {
  if (text.size() > max_length)
    reject("Identifier: nome excede o comprimento máximo admitido (sem truncamento silencioso)");
  // '#' é marcador de geração; nomes de usuário não o usam (D18).
  if (origin == Origin::User && text.find('#') != std::string_view::npos)
    reject("Identifier: marcador '#' pertence ao gerador de identificadores");

  // Copia por bloco: o tamanho já foi validado contra max_length, então não há laço nem índice a
  // questionar, e memcpy expressa melhor a intenção que atribuição elemento a elemento.
  std::memcpy(data_, text.data(), text.size());
  length_ = static_cast<std::uint16_t>(text.size());
  data_[length_] = '\0';
  origin_ = origin;
}

std::string_view identifier_text(const Identifier& id) { return id.text(); }


// --- métodos extraídos do header (declarações ficam no .hpp) ---

SYMMATH_API bool Identifier::empty() const { return length_ == 0; }

SYMMATH_API Identifier::Origin Identifier::origin() const { return origin_; }

SYMMATH_API bool Identifier::generated() const { return origin_ == Origin::Generated; }

SYMMATH_API std::uint16_t Identifier::length() const { return length_; }

SYMMATH_API std::string_view Identifier::text() const { return std::string_view(data_, length_); }

SYMMATH_API const char* Identifier::data() const { return data_; }

SYMMATH_API bool operator==(const Identifier& a, const Identifier& b) {
    return a.length_ == b.length_ && a.origin_ == b.origin_ &&
           std::string_view(a.data_, a.length_) == std::string_view(b.data_, b.length_);
  }

SYMMATH_API bool operator!=(const Identifier& a, const Identifier& b) { return !(a == b); }

SYMMATH_API bool operator<(const Identifier& a, const Identifier& b) {
    if (const int order = std::string_view(a.data_, a.length_).compare(
                              std::string_view(b.data_, b.length_)); order != 0)
      return order < 0;
    return static_cast<int>(a.origin_) < static_cast<int>(b.origin_);
  }

}  // namespace symmath
namespace std {
SYMMATH_API std::size_t hash<symmath::Identifier>::operator()(const symmath::Identifier& id) const noexcept {
    std::size_t seed = static_cast<std::size_t>(id.length()) * 2654435761u +
                       static_cast<std::size_t>(static_cast<int>(id.origin()));
    for (const char c : std::string_view(id.data(), id.length()))
      seed = seed * 31u + static_cast<unsigned char>(c);
    return seed;
  }
}  // namespace std