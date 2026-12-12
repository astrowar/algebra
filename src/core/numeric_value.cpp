// Impressão decimal de valor aproximado, sem depender de <iostream> nem de alocação escondida.
#include "symmath/core/numeric_value.hpp"

#include <cstdio>
#include <string>

namespace symmath {

std::string Numeric::to_string(unsigned decimals) const {
  // snprintf é a borda textual; nada de stringstream aqui (é o caminho que um visor de calculadora
  // usa, e ele não pode alocar por chamada).
  char buffer[64];
  const int written = std::snprintf(buffer, sizeof(buffer), "%.*f", static_cast<int>(decimals), value_);
  if (written <= 0 || static_cast<std::size_t>(written) >= sizeof(buffer))
    return std::string();   // estouro devolve vazio em vez de truncar silenciosamente
  return std::string(buffer, static_cast<std::size_t>(written));
}

}  // namespace symmath