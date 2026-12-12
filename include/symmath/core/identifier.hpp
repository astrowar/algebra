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
  // Procedência do nome: distingue quem ESCREVEU o símbolo de quem o GEROU.
  // Sem isso, `symbol("x#1")` digito pelo usuário colidiria com a renomeação alfa
  // (lambda(x, ...) aplicada a y) e com os sufixos de C#N das condições — o texto não carrega
  // esse informação, então ela vive no valor atômico.
  enum class Origin { User, Generated };

  Identifier() = default;
  Identifier(std::string_view text, Origin origin = Origin::User) : text_(text), origin_(origin) {}

  bool empty() const { return text_.empty(); }
  Origin origin() const { return origin_; }
  bool generated() const { return origin_ == Origin::Generated; }

  // Acesso reservado ao formatador e a diagnostico; nunca a algoritmos.
  const std::string& debug_text() const { return text_; }

  friend bool operator==(const Identifier& a, const Identifier& b) {
    return a.text_ == b.text_ && a.origin_ == b.origin_;
  }
  friend bool operator!=(const Identifier& a, const Identifier& b) { return !(a == b); }
  friend bool operator<(const Identifier& a, const Identifier& b) {
    if (a.text_ != b.text_) return a.text_ < b.text_;
    return static_cast<int>(a.origin_) < static_cast<int>(b.origin_);
  }

 private:
  std::string text_;
  Origin origin_ = Origin::User;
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
