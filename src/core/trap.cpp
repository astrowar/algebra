// Implementação do ponto único de entrada inválida — ver core/trap.hpp para o racional.
#include "symmath/core/trap.hpp"
#include "internal/trap_detail.hpp"

#include <cstdlib>
#include <string>

namespace symmath {

namespace {

/**
 * @details Encerra o processo pelo gancho de plataforma, distinguindo parâmetro malformado de overflow.
 * @param context Contexto da recusa.
 * @param kind 0 para parâmetro malformado, 1 para overflow.
 * @note Nunca retorna; o padrão é std::abort().
 */
[[noreturn]] void trap(const char* context, int kind) {
  // Sem SYMMATH_TRAP definido os parâmetros não têm uso no caminho padrão: marcar como usado
  // evita warning sem alterar comportamento.
  (void)context; (void)kind;
  // Exception-free em todo perfil: gancho substituível em tempo de compilação — plataformas
  // definem SYMMATH_TRAP(contexto, tipo). Padrão encerra o processo: determinístico e sem
  // tabela de desfazimento. `kind` distingue parâmetro malformado (0) de overflow (1) para
  // logging. Erros de USUÁRIO nunca chegam aqui — são coletados por parâmetro `err` antes da
  // chamada (core/error.hpp); reject() reserva-se a invariantes de programação.
#ifdef SYMMATH_TRAP
  SYMMATH_TRAP(context, kind);
#endif
  std::abort();
}

}  // namespace

void reject(const char* context) { trap(context, 0); }

void reject(std::string_view context) {
  // Sem exceções não há mensagem a transportar: o gancho recebe apenas o prefixo estático.
  trap(context.data(), 0);
}

void reject_overflow(const char* context) { trap(context, 1); }

}  // namespace symmath