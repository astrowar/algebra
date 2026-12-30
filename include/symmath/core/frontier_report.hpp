// FrontierReport — canal ADJUNTO de recusa ESTRUTURADA na fronteira algébrica.
//
// Extraido de failure.hpp: este header carrega Expression + FailureDetail por
// valor, entao so headers que publicam uma face `*_report` precisam dele.
// Headers que so usam FailureKind incluem failure_enums.hpp (folha, 37 linhas)
// em vez de failure.hpp (que re-exporta este struct + failure_detail).
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/failure_enums.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

// [DES12-F] Canal ADJUNTO de recusa ESTRUTURADA na fronteira algébrica (decisão D5
// SUPERADA PARCIALMENTE, docs/archive/questionario_decisoes.md §PACOTE PÓS-QUESTIONÁRIO): as APIs de manipulação
// que hoje devolvem a própria entrada como recusa silenciosa ganham irmãs `*_report` que retornam
// esta struct rica. Additive-only: nenhuma assinatura existente muda; o contrato R/A/L antigo
// permanece vivo e pinado enquanto as APIs puras viverem.
//
// REGRA DE PRECEDÊNCIA (mesma do TransformResult/RewriteOutcome, D14): quando `failed()` é true,
// apenas `failure`+`reason` são significativos — `expression` ecoa a entrada RECEBIDA para que o
// consumidor recupere a árvore sem recompor, mas NUNCA interprete `.expression` como resultado
// matemático sob recusa. Em sucesso (`failure == None`), `expression` é a forma transformada;
// identidade legítima (classe-L: "procurei e nada mudou") permanece None — não é erro.
// Mapeamento: InvalidArgument = fora do domínio esperado da operação (antiga recusa-classe-R/A);
// ResourceLimit = orçamento cortou o trabalho (ex.: truncamento em simplify, COR-02).
// `reason` nomeia o sítio de recusa com literal diagnóstico ASCII (ausência NAMED, precedente
// failure_kind_name/stop_reason_name) ou nullptr quando não há recusa.
struct FrontierReport {
  Expression expression;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
  // APPEND-ONLY (S-12 / include-others.md §1): sinal maquina-legivel de que a face `*_report`
  // consultou o parametro `Assumptions` recebido. Default false: faces sem `Assumptions` e
  // chamadas pre-existentes (3 campos) nao afirmam consulta; `complex_expand_report(...,
  // assumptions)` marca true porque o percurso de `walk` avalia as hipoteses (revalidacao:
  // o overload nao e mais compatibilidade sem efeito).
  bool assumptions_consulted = false;
  /**
   * @details Testa se o relatório carrega falha.
   * @return true quando failure não é FailureKind::None.
   */
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

}  // namespace symmath
