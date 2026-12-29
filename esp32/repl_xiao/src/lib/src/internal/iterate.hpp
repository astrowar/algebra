// iterate.hpp — núcleo compartilhado dos laços de ponto fixo (T5/SC-20).
//
// Dois laços tinham a MESMA ordem de checagens e apenas traduziam o desfecho
// para canais diferentes: engine/patterns.cpp::rewrite_to_stable (ponto fixo ou
// teto de ResourceLimits -> reject_overflow) e
// engine/composition.cpp::fixed_point_core (CompositionOutcome com reason
// nomeada). Este núcleo preserva, por construção, a ordem observável:
//
//   1. orçamento pré-passo sobre `current` (antes de alocar dentro do passo);
//   2. passo;
//   3. passo nulo é ausência (somente quando `null_is_failure` — o functor de
//      fixed_point recusa; rewrite_pass adota o nulo como forma, como antes);
//   4. ponto fixo (next == current) — ANTES dos tetos de adoção;
//   5. teto de nós sobre `next` (antes de adotar);
//   6. orçamento de memória na adoção sobre `next`;
//   7. detecção de ciclo contra o histórico (somente quando `detect_cycles`).
//
// `rules::transform` NÃO usa este núcleo: verifica tetos de nós/memória ANTES
// do ponto fixo e tem detecção de ciclo opcional — ordem observável distinta.
// `simplify_recursive` também não: aceita apenas passos que ESTRICTAMENTE
// reduzem o custo (ou fecham em constante), não mera igualdade.
//
// O núcleo devolve a ÚLTIMA forma computada (`next`) em todos os desfechos
// exceto PreStepBudget, onde devolve a forma observável anterior (a inicial
// quando nenhum passo rodou) — exatamente o que fixed_point_core publicava.
#pragma once

#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath {
namespace internal {

enum class IterateStatus {
  FixedPoint,
  Cycle,
  PreStepBudget,
  NodeCeiling,
  AdoptionMemory,
  NullStep,
  IterationCeiling,
};

struct IterateOutcome {
  Expression value;  // última forma computada (ver nota no cabeçalho)
  IterateStatus status;
  long long passes;  // avaliações do passo executadas
};

/**
 * @details Itera um passo até ponto fixo, ciclo ou qualquer teto atingido.
 * @param current Forma inicial.
 * @param max_passes Número máximo de avaliações do passo.
 * @param step Função que produz a próxima forma a partir da atual.
 * @param pre_step_budget Checagem de orçamento executada sobre a forma atual antes de cada passo.
 * @param node_ceiling Checagem do teto de nós executada sobre a próxima forma.
 * @param adoption_memory Checagem de memória executada sobre a próxima forma antes de adotá-la.
 * @param detect_cycles Habilita a detecção de ciclos contra o histórico de formas.
 * @param null_is_failure Trata um passo nulo como falha em vez de adotá-lo como forma.
 * @return Desfecho da iteração e a última forma computada (a forma observável anterior em caso de PreStepBudget).
 */
template <typename Step, typename PreStep, typename NodeCheck, typename MemoryCheck>
IterateOutcome iterate_until_stable(Expression current, long long max_passes, Step&& step,
                                    PreStep&& pre_step_budget, NodeCheck&& node_ceiling,
                                    MemoryCheck&& adoption_memory, bool detect_cycles,
                                    bool null_is_failure) {
  std::vector<Expression> seen;
  if (detect_cycles) seen.push_back(current);
  Expression last_next;  // forma observável anterior; nula até o primeiro passo
  for (long long pass = 0; pass < max_passes; ++pass) {
    if (pre_step_budget(current)) return {last_next, IterateStatus::PreStepBudget, pass};
    Expression next = step(current);
    last_next = next;
    if (null_is_failure && next.is_null()) return {next, IterateStatus::NullStep, pass + 1};
    if (next == current) return {next, IterateStatus::FixedPoint, pass + 1};
    if (node_ceiling(next)) return {next, IterateStatus::NodeCeiling, pass + 1};
    if (adoption_memory(next)) return {next, IterateStatus::AdoptionMemory, pass + 1};
    if (detect_cycles) {
      for (const Expression& form : seen)
        if (form == next) return {next, IterateStatus::Cycle, pass + 1};
      seen.push_back(next);
    }
    current = std::move(next);
  }
  return {current, IterateStatus::IterationCeiling, max_passes};
}

}  // namespace internal
}  // namespace symmath
