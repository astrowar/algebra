// MARCAÇÃO DA SUPERFÍCIE PÚBLICA — o que o usuário consome de fora.
//
// Problema: o Apêndice D lista símbolos por inferência sintática ("parece uma declaração"). Isso
// responde "o que existe", não "o que é contrato público". As duas perguntas divergem assim que
// alguém mexe num helper interno: um tipo novo aparece em D sem ser superfície, e um enumerador ou
// campo marcado como estável some da lista sem ninguém notar. Ferramenta EXTERNA (doxygen, clangd,
// linters de ABI, script de release) só consegue rastrear o que consegue ver no CÓDIGO — então a
// marca precisa estar no header, não na prosa gerada.
//
// O que `SYMMATH_API` faz, e o que não faz:
//   * marca a declaração como superfície pública consumida pelo usuário (contrato estável dentro
//     da política da seção de decisões de docs/API.md);
//   * em build de biblioteca compartilhada vira visibilidade "default" — símbolo exportado;
//   * em build header-only/estático expande para NADA: zero custo de código e zero tamanho, o que
//     importa nas medições de tamanho (README) e nos alvos embarcados.
//
// Como as ferramentas rastreiam:
//   grep -rn 'SYMMATH_API' include/                     # superfície declarada
//   bash tools/mark_api.sh --check                      # toda declaração pública está marcada?
//   bash tools/gen_api_surface.sh --check               # assinaturas em dia + completude D→E
// Os apêndices D e E passam a exibir a coluna de marcação, e o teste `api_public_markers` falha se
// uma declaração pública escapar sem marca.
#pragma once
#include "symmath/core/api.hpp"
#pragma once

// Visibility("default") só significa algo quando há exportação a controlar; nos demais casos a
// macro é vazia e o compilador remove tudo. Symlinks/handelles de DLL ficam para quando houver
// build compartilhado real — hoje o alvo é estático e header-only.
#if defined(SYMMATH_BUILD_SHARED) && (defined(__GNUC__) || defined(__clang__))
#  define SYMMATH_EXPORT __attribute__((visibility("default")))
#else
#  define SYMMATH_EXPORT
#endif

// Marca de superfície pública. Use ANTES de qualquer outro especificador na declaração:
//
//   SYMMATH_API Expression symbol(std::string_view name);
//   SYMMATH_API [[noreturn]] void reject(const char* context);
//
// Nunca marcar: detalhes de implementação, campos privados, tipos auxiliares de diagnóstico nem
// funções marcadas como stub — essas são rastreadas por outro marcador (see below).
#define SYMMATH_API SYMMATH_EXPORT

// Declaração que ainda NÃO é resultado: entra na superfície para ser chamada, mas o motor devolve a
// própria entrada (ver engine/status.hpp, Operation e o comportamento de stub). Separar as duas
// categorias é o que permite a ferramenta externa reportar "N públicas, M esqueléticas" em vez de
// tratá-las como igual — foi a confusão que motivou esta marca.
#define SYMMATH_STUB SYMMATH_EXPORT
