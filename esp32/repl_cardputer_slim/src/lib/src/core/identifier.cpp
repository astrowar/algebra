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

}  // namespace symmath