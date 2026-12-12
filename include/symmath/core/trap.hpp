// Entrada inválida: um único ponto de decisão sobre COMO reportar.
//
// Contexto: a política D8/D17 diz que entrada inválida lança em vez de virar resultado silencioso.
// Isso custa ~15% do binário (.eh_frame + .gcc_except_table medidos com bloaty), caro num MCU. Em
// vez de espalhar `#ifdef` pelos sítios de validação, todos passam por AQUI.
//
// Dois comportamentos, escolhidos em tempo de COMPILAÇÃO e nunca em execução:
//   * padrão                     — lança exceção derivada de std::logic_error/overflow_error;
//   * SYMMATH_NO_EXCEPTIONS      — chama o gancho de plataforma (padrão: abort) sem desempilhar.
//     Em alvo embarcado entrada inválida é erro de PROGRAMAÇÃO, não condição recuperável.
//
// Recuperabilidade não se perde: quem precisa validar sem romper usa os acessores defensivos
// (`try_rational()`, `try_symbol_identity()`, `try_fn_kind()`) antes de construir.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

namespace symmath {

// Reporta entrada inválida. NUNCA retorna.
SYMMATH_API [[noreturn]] void reject(const char* context);
SYMMATH_API [[noreturn]] void reject(std::string_view context);

// Magnitude fora do intervalo: tipo distinto porque o chamador pode querer tratá-la à parte
// (diferente de "parâmetro malformado"), mesmo sem exceções habilitadas.
SYMMATH_API [[noreturn]] void reject_overflow(const char* context);

}  // namespace symmath
