// Utilidade de conversao enum -> const char* para os TESTES (e so para eles).
//
// O nucleo da lib nao carrega strings: as conversoes vivem em
// include/symmath/localize/names.hpp (modulo symmath_localize, separado).
// Os testes asserem sobre nomes ASCII historicos via esta utilidade, sem
// depender dos headers de origem de cada enum. O REPL (ui/esp32) usa
// const char* por padrao — mesma forma de retorno dos helpers.
//
// Uso: #include "localize_util.hpp" (harness.hpp ja o inclui; TUs fora do
// harness incluem direto).
#pragma once

#include "symmath/localize/names.hpp"

namespace symmath::testing {

// Comparacao de nome de enum contra o literal historico, sem std::string
// intermediario na assercao. Mantem o foco do teste no VALOR do enum.
template <class Enum>
inline bool name_is(Enum value, const char* (*name_fn)(Enum), const char* expected) {
  return std::string_view(name_fn(value)) == std::string_view(expected);
}

}  // namespace symmath::testing
