// Entrada inválida: um único ponto de decisão sobre COMO reportar.
//
// Contexto: a política D8/D17 diz que entrada inválida lança em vez de virar resultado silencioso.
// Isso custa ~15% do binário (.eh_frame + .gcc_except_table medidos com bloaty), caro num MCU. Em
// vez de espalhar `#ifdef` pelos sítios de validação, todos passam por AQUI.
//
// Comportamento único, em todo perfil (exception-free desde dez/2026): chama o gancho de
// plataforma (padrão: abort) sem desempilhar. Entrada inválida que é condição de USUÁRIO
// nunca chega aqui — é coletada por parâmetro `err` (core/error.hpp) antes da chamada;
// reject() reserva-se a invariantes de programação quebradas.
//
// Recuperabilidade não se perde: quem precisa validar sem romper usa os acessores defensivos
// (`try_rational()`, `try_symbol_identity()`, `try_fn_kind()`) antes de construir.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

namespace symmath {

/**
 * @details Reporta entrada inválida e encerra sem retornar.
 * @param context Contexto estático da recusa.
 * @note Só para invariantes de programação quebradas; entrada de usuário é coletada antes.
 */
SYMMATH_API [[noreturn]] void reject(const char* context);
/**
 * @details Reporta entrada inválida e encerra sem retornar.
 * @param context Contexto da recusa.
 * @note Só para invariantes de programação quebradas; entrada de usuário é coletada antes.
 */
SYMMATH_API [[noreturn]] void reject(std::string_view context);

/**
 * @details Reporta magnitude fora do intervalo e encerra sem retornar.
 * @param context Contexto estático da recusa.
 * @note Tipo distinto de reject para que o chamador possa distinguir overflow de parâmetro malformado.
 */
SYMMATH_API [[noreturn]] void reject_overflow(const char* context);

}  // namespace symmath
