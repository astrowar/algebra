// Parser público texto→Expression — fatia-α da arbitragem DEC-49 (registro_decisoes.md).
//
// SUPERFÍCIE NOVA ISOLADA DE PROPÓSITO: vive em header próprio para que a fatia seja reversível
// atomicamente por remoção, sem tocar o hot-file compartilhado expression.hpp (critério Q0).
// Aditivo-only (regra 2): nenhuma declaração existente é alterada por este header.
//
// CONTRATO-GRAMÁTICA (tabela pinada ANTES do código pela DEC-49; cada linha tem teste
// discriminante individual em tests/core_parse_test.cpp; mudança de convenção exige reabertura
// nominal da arbitragem):
//   expr   := termo (('+'|'-') termo)*
//   termo  := unario (('*'|'/') unario)*          // ESQUERDA-ASSOCIATIVA (L3)
//   unario := ('-'|'+') unario | potencia         // L1: unário liga MAIS FRACO que potência,
//                                                 //     logo -2^2 = -(2^2), nunca (-2)^2
//   potencia := atomico ['^' unario]              // L2: DIREITA-ASSOCIATIVA: 2^3^2 = 2^(3^2)
//   atomico:= numero | nome | '(' expr ')' | '|' expr '|'
//   numero := digitos                          // inteiro arbitrário (D7), EXATO
//           | digitos '.' digitos              // decimal finito => Rational EXATO (Q1: 1.5≡3/2;
//                                              // nunca Numeric/D29 nem "precisão padrão")
//           | digitos '/' digitos              // fração literal normalizada (denominador ≠ 0)
//   nome   := constante pi/e/i | função-do-catalogo-unária '(' expr ')' | símbolo
//
// RECUSAS NOMEADAS (canal da casa; try_parse JAMAIS lança nos dois modos de compilação):
//   * entrada vazia ou só-whitespace; operador órfão; parêntese desbalanceado; texto não consumido;
//   * Q2: SEM multiplicação implícita nesta fatia — "2x", "2(x+1)", adências numéricas são
//     recusadas com motivo até a fatia-β; SEM açúcar de adjacência "3+2i" (mas "3+2*i" parseia,
//     pois i é constante — Q4);
//   * Q5: SEM notação científica ("1e3") — dígitos imediatamente seguidos de e/E são recusados;
//   * Q6: qualquer byte ≥0x80 é recusado com posição (unicode é fatia-γ); ASCII-only;
//   * Q7: nome desconhecido seguido de '(' é recusa nomeada (protege COR-01b contra fabricação
//     de chamadas de função inexistente); constante seguida de '(' também recusa;
//   * funções do catálogo exigem exatamente UM argumento na α (multi-argumento recusa nomeada);
//     nomes de catálogo não-escalares (relacionais/lógicos/O) NÃO são aplicáveis na α;
//   * fração literal com denominador zero: recusa nomeada (try_parse não pode invocar fábricas
//     que trap-ezam em SYMMATH_NO_EXCEPTIONS, logo a detecção é prévia e local).
//
// DEGENERADAS VINCULANTES (DEC-49 §degeneradas): recusa-JAMAIS-crash —
//   * profundidade/aninhamento acima do canal único D4 (internal::stack_budget_max_depth()):
//     FailureKind::ResourceLimit, jamais abort nem estouro de pilha;
//   * corrente de dígitos além do teto declarado kMaxLiteralDigits (defensivo: Integer é
//     arbitrário, o teto evita consumo desproporcional na fronteira pública): ResourceLimit;
//     truncamento silencioso é PROIBIDO — ou o literal inteiro cabe, ou há recusa;
//   * identificador acima de Identifier::max_length: InvalidArgument nomeado.
// Em parse() as duas classes ResourceLimit roteiam por reject_overflow() e as demais por
// reject() — o ponto único de decisão D8/D17 (core/trap.hpp) cobre os dois modos de compilação.
//
// OFFSET (declarada aqui, consumida pelos testes): posição 1-based do BYTE OFENSOR no texto;
// erros de fim-de-entrada reportam size()+1; correntes de dígitos acima do teto reportam o
// início da corrente; estouro de profundidade reporta o parêntese de abertura do grupo MAIS
// EXTERNO (ou 1 quando não há grupo). Em sucesso, offset é 0 e não tem significado.
// Primeiro erro vence (Q3): try_parse devolve apenas o PRIMEIRO erro encontrado na descida.
#pragma once
#include "symmath/core/api.hpp"

#include <cstddef>
#include <string_view>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

struct ParseOutcome {
  Expression expression;        // AST válido SOMENTE quando failure == FailureKind::None
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr; // literal ASCII nomeando o sítio da recusa; nullptr em sucesso
  std::size_t offset = 0;       // posição 1-based do primeiro erro (ver comentário acima)
};

// Canal ESTRUTURADO (precedente FrontierReport/failure.hpp): status antes de valor (M3/A5).
// Determinística e pura (C1); nunca lança exceção em nenhum modo de compilação.
SYMMATH_API ParseOutcome try_parse(std::string_view text);

// Açúcar sintático: falha passa pelo canal único da casa — reject() nas recusas lexicais/
// sintáticas e reject_overflow() nas classes ResourceLimit (profundidade/corrente de dígitos).
SYMMATH_API Expression parse(std::string_view text);

}  // namespace symmath