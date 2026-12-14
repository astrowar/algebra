// Falhas — tres categorias distintas, conforme item 3.3 do feedback.
//
// Nao se deve transformar qualquer falha em Expression nula. As situacoes sao:
//
//   ausencia de resultado matematico   -> Expression() (is_null())
//   entrada invalida                   -> excecao (std::domain_error) na construcao
//   limite computacional atingido      -> resultado estruturado com motivo
//
// Este modulo fornece apenas a enumeracao e o diagnostico dos motivos; quem produz
// resultados estruturados (TransformResult, RewriteOutcome) passa a carregar o campo
// `failure` desta enumeracao.
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

enum class FailureKind {
  None,            // operacao concluiu dentro dos limites
  NotSupported,    // operacao ainda nao tem implementacao (estagio esqueleto)
  InvalidArgument, // entrada fora do dominio esperado (ex.: denominador zero)
  ResourceLimit     // iteracoes, profundidade, nos ou orcamento temporal estourados
};

SYMMATH_API const char* failure_kind_name(FailureKind kind);   // diagnostico

SYMMATH_API bool is_failure(FailureKind kind);

// [DES12-F] Canal ADJUNTO de recusa ESTRUTURADA na fronteira algébrica (decisão D5
// SUPERADA PARCIALMENTE, docs/decisiones.md §PACOTE PÓS-QUESTIONÁRIO): as APIs de manipulação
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
  const char* reason = nullptr;
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

}  // namespace symmath
