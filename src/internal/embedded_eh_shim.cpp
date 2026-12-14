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
// Fora do perfil embarcado (exceções LIGADAS) este arquivo compila VAZIO — nada muda no host.
#if defined(SYMMATH_NO_EXCEPTIONS)

#include <cstddef>

// A symbolagem da ABI Itanium é C-LINKAGE (nm do vterminate mostra __cxa_demangle sem mangling);
// extern "C" garante que esta definição FORTE casa com a referência do archive.
extern "C" char *__cxa_demangle(const char *, char *, size_t *, int *status) {
  if (status != nullptr) *status = -1;
  return nullptr;
}

#endif  // SYMMATH_NO_EXCEPTIONS