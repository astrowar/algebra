// Enderecos de partes — ESQUELETO (valor tipado, sem strings).
//
// traduz a superficie de Part/First/Last sem cair em inteiros soltos: um endereco
// diz qual especie de selecao foi pedida, e o restante fica nos campos.
//
//   position(n)      parte n-esima, comeca em 1            (Part[expr, n])
//   from_end(n)      contada a partir do fim                (Part[expr, -n])
//   all()            todas as partes em ordem               (Part[expr, All])
//   span(a, b)       intervalo inclusivo                     (Part[expr, a;;b])
//
// O endereco nao conhece o tamanho da expressao: validacao pertence a quem extrai
// (part/devolvem Expression nula fora de alcance).
//
// CONTRATOS DE CASOS EXTREMOS (item 5.5 do feedback), a serem honrados pela extracao:
//
//   position(n), n >= 1     parte n-esima; n == 0 e INVALIDO (indice base 1)
//   position(n), n <= -1    invalido: use from_end(-n); ambiguidade evitada por tipo
//   from_end(n), n >= 1     contada a partir do fim; from_end(0) e INVALIDO
//   all()                   todas as partes em ordem; em no atomico -> Expression()
//   span(a, b)              intervalo INCLUSIVO; a > b produz selecao VAZIA (nao erro)
//   qualquer indice fora dos limites                 -> Expression() (ausencia)
//
// Politicas adotadas: indice invalido por construcao = trap de plataforma (abort, sem
// unwinding) via reject() — ver core/trap.hpp; exception-free em todo perfil.
// indice valido porem fora do alvo = ausencia estruturada (Expression()), nunca zero,
// lista vazia nem silencio. A escolha fica registrada aqui antes da implementacao.
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/trap.hpp"

namespace symmath {

enum class IndexKind { Position, FromEnd, All, Span };

/**
 * @details Retorna o nome diagnóstico de um IndexKind.
 * @param kind Tipo de índice consultado.
 * @return Literal ASCII do tipo; "?" para valor fora do enum.
 */
SYMMATH_API const char* index_kind_name(IndexKind kind);

struct Index {
  IndexKind kind = IndexKind::Position;
  long long start = 0;  // Position / FromEnd / limite inicial do Span
  long long stop = 0;   // limite final do Span (inclusivo)
};

/**
 * @details Cria um índice pela posição n-ésima, base 1.
 * @param n Posição, maior ou igual a 1.
 * @note n < 1 recusa via trap; use from_end(-n) para contagem a partir do fim.
 */
SYMMATH_API inline Index position(long long n) {
  if (n >= 1) return Index{IndexKind::Position, n, 0};
  reject("position: exige n >= 1 (indice base 1); use from_end(-n)");
}

/**
 * @details Cria um índice contado a partir do fim.
 * @param n Quantidade a partir do fim, maior ou igual a 1.
 * @note n < 1 recusa via trap.
 */
SYMMATH_API inline Index from_end(long long n) {
  if (n >= 1) return Index{IndexKind::FromEnd, n, 0};
  reject("from_end: exige n >= 1");
}

/**
 * @details Cria um índice que seleciona todas as partes em ordem.
 */
SYMMATH_API inline Index all() { return Index{IndexKind::All, 0, 0}; }
/**
 * @details Cria um índice de intervalo inclusivo.
 * @param from Limite inicial inclusivo.
 * @param to Limite final inclusivo.
 * @note from > to produz seleção vazia, não erro.
 */
SYMMATH_API inline Index span(long long from, long long to) {
  return Index{IndexKind::Span, from, to};
}

/**
 * @details Testa igualdade estrutural entre índices.
 * @param left Primeiro índice.
 * @param right Segundo índice.
 * @return true quando espécie e limites coincidem.
 */
SYMMATH_API bool index_equal(const Index& left, const Index& right);

}  // namespace symmath
