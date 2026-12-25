// embedded_eh_shim.cpp — shim de LINK sob SYMMATH_NO_EXCEPTIONS (perfil embarcado).
//
// Por quê existe: no link ESTÁTICO (-static, mundo ESP32) a cadeia crt→eh_terminate→vterminate
// puxa libstdc++.a(cp-demangle.o) (~58 KB de seções medidas) só para imprimir o nome mangled de
// exceções em caminhos de terminate — código morto conceitual sob NO_EXCEPTIONS (nada lança; o
// caminho de falha da library é reject()/abort em core/trap.cpp). Definir esta SIMBOLOGIA AQUI faz
// o resolvedor de símbolos encontrar definição FORTE antes de buscar o membro do archive, e o
// demangler nunca entra no link. Medição do ganho vive em docs/size_ledger.md §9.
//
// Semântica: quem chamar recebe ausência honesta (nullptr + status=-1 inválido), nunca palpite.
// Exception-free em todo perfil (desde dez/2026): o shim é incondicional — nada lança.
#include <cstddef>

/**
 * @details Recusa o demangling de símbolos Itanium devolvendo ausência honesta.
 * @return Sempre nullptr, com *status igual a -1 quando `status` não é nulo.
 * @note Shim de link para builds sem exceções: a demangling nunca é executada.
 */
extern "C" char *__cxa_demangle(const char *, char *, size_t *, int *status) {
  if (status != nullptr) *status = -1;
  return nullptr;
}
