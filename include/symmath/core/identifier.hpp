// Identificadores atomicos — a representacao de um simbolo.
//
// Um Identifier NAO e uma string semantica: eh um token atomico usado como
// identidade. Nada na biblioteca o decompoe, compara caractere a caractere ou
// interpreta seu conteudo; ele existe apenas para que "xy" e x*y continuem sendo
// valores distintos. Texto aparece somente na borda de formatacao.
#pragma once

#include <functional>
#include <iosfwd>
#include <string>
#include <string_view>

namespace symmath {

class Identifier {
 public:
  Identifier() = default;
  Identifier(std::string_view text) : text_(text) {}

  bool empty() const { return text_.empty(); }

  // Acesso reservado ao formatador e a diagnostico; nunca a algoritmos.
  const std::string& debug_text() const { return text_; }

  friend bool operator==(const Identifier& a, const Identifier& b) {
    return a.text_ == b.text_;
  }
  friend bool operator!=(const Identifier& a, const Identifier& b) { return !(a == b); }
  friend bool operator<(const Identifier& a, const Identifier& b) {
    return a.text_ < b.text_;
  }

 private:
  std::string text_;
};

std::ostream& operator<<(std::ostream& os, const Identifier& id);

}  // namespace symmath

namespace std {
template <>
struct hash<symmath::Identifier> {
  std::size_t operator()(const symmath::Identifier& id) const noexcept {
    return std::hash<std::string>()(id.debug_text());
  }
};
}  // namespace std
