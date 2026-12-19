// Implementação do ponto único de entrada inválida — ver core/trap.hpp para o racional.
#include "symmath/core/trap.hpp"

#include <cstdlib>
#include <string>

#ifndef SYMMATH_NO_EXCEPTIONS
#include <stdexcept>
#endif

namespace symmath {

namespace {

[[noreturn]] void trap(const char* context, int kind) {
  // Sem SYMMATH_TRAP definido os parâmetros não têm uso no caminho padrão: marcar como usado
  // evita warning sem alterar comportamento.
  (void)context; (void)kind;
#ifdef SYMMATH_NO_EXCEPTIONS
  // Gancho substituível em tempo de compilação: plataformas definem SYMMATH_TRAP(contexto, tipo).
  // Padrão encerra o processo — determinístico e sem tabela de desfazimento, que é o que se paga
  // por não ter exceções. `kind` distingue parâmetro malformado (0) de overflow (1) para logging.
#ifdef SYMMATH_TRAP
  SYMMATH_TRAP(context, kind);
#endif
  std::abort();
#else
  if (kind == 1) throw std::overflow_error(context);
  throw std::domain_error(context);
#endif
}

}  // namespace

void reject(const char* context) { trap(context, 0); }

void reject(std::string_view context) {
#ifdef SYMMATH_NO_EXCEPTIONS
  // Sem exceções não há mensagem a transportar: o gancho recebe apenas o prefixo estático.
  trap(context.data(), 0);
#else
  trap(std::string(context).c_str(), 0);
#endif
}

void reject_overflow(const char* context) { trap(context, 1); }

}  // namespace symmath