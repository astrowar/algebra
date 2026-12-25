// internal/unreachable.hpp — caminho-inalcancçável PORTÁTIL (fail-loud sem extensão de compiler).
//
// Por quê existe: dois pontos da casa declaravam `__builtin_unreachable()` diretamente
// (assumptions.cpp, format.cpp) como fail-loud para enumerador novo sem nome. Isso é extensão GCC/Clang:
// sob MSVC o cabeçalho inteiro deixava de compilar — medido: error C3861 '__builtin_unreachable'.
// Como a superfície pública foi sempre compilada também por usuários de MSVC, o helper abaixo dá o MESMO
// contrato nos três toolsets: GCC/Clang -> __builtin_unreachable(); MSVC -> __assume(0); resto -> abort()
// nomeado (ausência declarada em vez de comportamento indefinido silencioso).
//
// Contrato: NUNCA retorna. Chamadores não devem depender de valor de retorno após a chamada.
#pragma once

#include <cstdlib>   /* std::abort: caminho nominal para toolsets sem caminho inalcancçável */

namespace symmath {
namespace internal {

/**
 * @details Sinaliza um caminho inalcançável de forma portátil, sem retornar.
 * @param context Contexto do ponto inalcançável.
 * @note Nunca retorna: GCC/Clang usam __builtin_unreachable, MSVC usa __assume(0) e demais toolsets abortam.
 */
[[noreturn]] inline void unreachable_named(const char* context) {
#if defined(__GNUC__) || defined(__clang__)
  (void)context;
  __builtin_unreachable();
#elif defined(_MSC_VER)
  (void)context;
  __assume(0);
#else
  std::abort();   /* ausência nomeada: toolset sem caminho inalcancçável declarado */
#endif
}

}  // namespace internal
}  // namespace symmath

#define SYMMATH_UNREACHABLE(context) ::symmath::internal::unreachable_named(context)
