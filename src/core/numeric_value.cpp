// Impressão decimal de valor aproximado. A formatação em si mora em internal/text: aqui só se decide
// a política de falha (string vazia em vez de truncamento silencioso) e nenhum stream é tocado.
#include "symmath/core/numeric_value.hpp"

#include <string>

#include "internal/text.hpp"

namespace symmath {

std::string Numeric::to_string(unsigned decimals) const {
  std::string rendered;
  if (!text::format_fixed(value_, decimals, rendered)) return std::string();
  return rendered;
}

}  // namespace symmath
