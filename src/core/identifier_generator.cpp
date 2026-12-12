// ESQUELETO: identificadores internos derivados de forma deterministica.
#include "symmath/core/identifier_generator.hpp"

#include <cstdio>

#include "symmath/core/trap.hpp"

namespace symmath {

IdentifierGenerator::IdentifierGenerator(Identifier base, unsigned long long counter)
    // Cópia direta: Identifier é trivialmente copiável, então std::move aqui seria teatro.
    : base_(base), counter_(counter) {}

Identifier IdentifierGenerator::generate() const {
  // Monta direto no buffer do token: nada de std::string intermediário. O sufixo visível existe só
  // como conveniência de impressão; a identidade é o Identifier completo (D18).
  char buffer[Identifier::max_length + 1];
  const std::size_t base_length = base_.length();
  for (std::size_t i = 0; i < base_length; ++i) buffer[i] = base_.data()[i];
  buffer[base_length] = '#';

  const int written =
      snprintf(buffer + base_length + 1, Identifier::max_length - base_length, "%llu", counter_);
  if (written <= 0)
    reject("IdentifierGenerator: contador não cabe no identificador resultante");

  return Identifier(std::string_view(buffer, base_length + 1 + static_cast<std::size_t>(written)),
                    Identifier::Origin::Generated);
}

IdentifierGenerator IdentifierGenerator::advance() const {
  return IdentifierGenerator(base_, counter_ + 1);
}

}  // namespace symmath
