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
//
// [UNIFICACAO DE NOMES — canonico da casa, ver docs/MIGRATION.md]
//   1. Canal de falha estruturada: UM unico sufixo `*_report` devolvendo struct rica
//      {valor, FailureKind, reason} (FrontierReport/MatrixReadReport/...).
//      A familia legado `*_with_status` foi renomeada para `*_report` (sem aliases duradouros).
//      `try_*` PERMANECE como familia distinta de validacao sem-trap (optional/bool + out-param
//      opcional FrontierReport) — nao e canal de fronteira, e acessorio defensivo.
//   2. Faces aproximadas opt-in: prefixo `n_` (n_value, n_roots, n_sum, n_product,
//      n_integrate, n_ode_solve, n_evaluate). O string-do-catalogo Operation/* segue o
//      vocabulario Historico pinado (DEC-35: valores append-only; strings de diagnostico).
//   3. Assumptions: SEMPRE parametro posicional imediatamente ANTES de options, nunca um
//      campo dentro de options (IntegrateOptions::assumptions removido na unificacao A3).
//   4. Sufixos de tipo-resultado: `Result` para todo resultado estruturado novo;
//      `Outcome` permanece reservado as rotas iterativas legadas (CompositionOutcome etc.).
//   5. MATRIZ NORMATIVA DE MOTIVOS ([B1]): os literais canonicos de `reason` por familia
//      (numeric/algebra/solver/calculus/linalg/engine) tabulam em core/failure_matrix.hpp —
//      SOMENTE-LEITURA, append-only, fiel ao codigo. Motivo literal novo passa por la antes de
//      nascer em src/**; familias com canal TIPADO (solver/calculus) ficam registradas la como
//      linhas `reason == nullptr`, que é justamente a norma "nao inventar literal aqui".
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

enum class FailureKind {
  None,            // operacao concluiu dentro dos limites
  NotSupported,    // operacao ainda nao tem implementacao (estagio esqueleto)
  InvalidArgument, // entrada fora do dominio esperado (ex.: denominador zero)
  ResourceLimit,   // iteracoes, profundidade, nos ou orcamento temporal estourados
  // APPEND-ONLY (E-01/DEC-35): valores 0..3 acima sao estaveis bit-a-bit; novos
  // valores so sao acrescentados no fim. ResourceLimit permanece legal como valor
  // legado (catch-all historico); os valores abaixo o substituem em novos sitios.
  BudgetExhausted,    // um teto/orcamento cortou o trabalho (retentavel com maior orcamento)
  NotProven,          // candidato existe, mas um gate de verificacao nao fechou
  SingularityEncountered, // polo/singularidade nao-integravel encontrada (E-07)
  Divergent,          // serie/soma provada divergente (nao e "nao implementado")
  Incomplete          // resultado parcial publicado; completude nao estabelecida (E-01)
};

/**
 * @details Retorna o nome diagnóstico canônico de um FailureKind.
 * @param kind Tipo de falha consultado.
 * @return Literal ASCII do tipo; "?" para valor fora do enum.
 */
SYMMATH_API const char* failure_kind_name(FailureKind kind);

/**
 * @details Testa se um FailureKind representa falha.
 * @param kind Tipo de falha consultado.
 * @return true quando o tipo não é FailureKind::None.
 */
SYMMATH_API bool is_failure(FailureKind kind);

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
  const char* reason = nullptr;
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
