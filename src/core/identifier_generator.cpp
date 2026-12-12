// ESQUELETO: identificadores internos derivados de forma deterministica.
#include "symmath/core/identifier_generator.hpp"

namespace symmath {

IdentifierGenerator::IdentifierGenerator(Identifier base, unsigned long long counter)
    : base_(std::move(base)), counter_(counter) {}

Identifier IdentifierGenerator::generate() const {
  // Concatenacao textual acontece AQUI, na borda: o resultado e um token atomico novo,
  // nunca uma string semantica reutilizada por algoritmos.
  std::string text = base_.debug_text();
  text += '#';
  text += std::to_string(counter_);
  return Identifier(std::string_view(text), Identifier::Origin::Generated);
}

IdentifierGenerator IdentifierGenerator::advance() const {
  return IdentifierGenerator(base_, counter_ + 1);
}

}  // namespace symmath
