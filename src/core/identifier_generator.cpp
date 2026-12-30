// ESQUELETO: identificadores internos derivados de forma deterministica.
#include "symmath/core/identifier_generator.hpp"

#include "internal/text.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

IdentifierGenerator::IdentifierGenerator(Identifier base, unsigned long long counter)
    // Cópia direta: Identifier é trivialmente copiável, então std::move aqui seria teatro.
    : base_(base), counter_(counter) {}

Identifier IdentifierGenerator::generate() const {
  // Escrita no buffer do chamador, sem std::string intermediário e sem snprintf: o contador vira
  // dígito a dígito em internal/text, que é o único lugar com regra de formatação numérica.
  char buffer[Identifier::max_length + 1];
  const std::size_t base_length = base_.length();
  for (std::size_t i = 0; i < base_length; ++i) buffer[i] = base_.data()[i];
  buffer[base_length] = '#';

  const std::size_t available = Identifier::max_length - base_length;
  if (text::decimal_length(counter_) > available)
    reject("IdentifierGenerator: contador não cabe no identificador resultante");
  const std::size_t written =
      text::write_unsigned(buffer + base_length + 1, available, counter_);

  return Identifier(std::string_view(buffer, base_length + 1 + written),
                    Identifier::Origin::Generated);
}

IdentifierGenerator IdentifierGenerator::advance() const {
  // REVIEW(defect)[likely]: advance() at counter_ == ULL_MAX wraps silently to 0, reissuing token base#0; expected overflow refusal.
  return IdentifierGenerator(base_, counter_ + 1);
}

}  // namespace symmath
