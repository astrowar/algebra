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

namespace symmath {

enum class FailureKind {
  None,            // operacao concluiu dentro dos limites
  NotSupported,    // operacao ainda nao tem implementacao (estagio esqueleto)
  InvalidArgument, // entrada fora do dominio esperado (ex.: denominador zero)
  ResourceLimit     // iteracoes, profundidade, nos ou orcamento temporal estourados
};

SYMMATH_API const char* failure_kind_name(FailureKind kind);   // diagnostico

SYMMATH_API bool is_failure(FailureKind kind);

}  // namespace symmath
