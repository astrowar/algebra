// Falhas — tres categorias distintas, conforme item 3.3 do feedback.
//
// Nao se deve transformar qualquer falha em Expression nula. As situacoes sao:
//
//   ausencia de resultado matematico   -> std::optional / Result<Expression> com Error
//                                         (is_null() só nas faces legadas `Expression`)
//   entrada invalida                   -> Error tipado (Result<Expression>) ou recusa
//                                         nomeada; nunca exceção de fluxo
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
// Re-export de compatibilidade: failure_enums (FailureKind/FailureFamily +
// failure_kind_name/is_failure) + failure_detail + FrontierReport.
// Headers novos devem incluir o header especifico (failure_enums.hpp,
// failure_detail.hpp ou frontier_report.hpp) em vez deste, para nao pagar
// o parse de Expression + failure_detail sem uso.
#include "symmath/core/failure_enums.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/frontier_report.hpp"
