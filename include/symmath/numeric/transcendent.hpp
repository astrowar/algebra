// [TRANSCENDENTES] Digitação HONESTA de pi/e — passo 3 do roadmap de consolidação
// (docs/arbitragem_rodada_consolidacao.md, decisão do dono "Digitação de transcendentes:
// Aprovar com restrições"). Semântica amarrada em tests/transcendent_test.cpp:
//   * π/e BRUTOS fecham em aproximação double ROTULADA (NumericOrigin::MachineApproximation);
//     a constante simbólica (Constant node) NÃO muda — segue existindo como exato;
//   * toda a precisão é CONSULTADA de include/symmath/core/machine_precision.hpp
//     (docs/machine_precision.md §4: "digitação futura consultará ESTA config") — zero literal
//     de precisão solto neste módulo;
//   * achieved_error é cota SUPERIOR ao erro real (resto da série + arredondamento do double),
//     no molde witness de recognize_rational/R5 — nunca palpite mudo;
//   * REGRA INEGOCIÁVEL: o resultado jamais volta a exato (to_rational() nullopt via facade);
//   * composição (pi*pi, 2*pi, pi+e…) fica [ADIADO]: MEDIDO, compor exigiria reabrir a borda
//     numeric_from_expression (recusa de constantes pineada em core_numbers [F1/rollout]) ou uma
//     segunda verdade de avaliação fora da trajetória auditável de n_value — recusa NOMEADA
//     "composed_transcendent_deferred" em vez de aproximação silenciosa.
#pragma once

#include "symmath/core/expression.hpp"
#include "symmath/core/numeric_facade.hpp"   // NumericOrigin — rótulo canônico append-only

#include <cstddef>

namespace symmath {

enum class TranscendentRefusal {
  ComposedDeferred,      // árvore composta com pi/e: só constantes BRUTAS são digitizadas ([ADIADO])
  InvalidDigitsRequest   // dígitos solicitados <= 0 (molde da recusa de n_value)
};

SYMMATH_API const char* transcendent_refusal_name(TranscendentRefusal refusal);

struct TranscendentDigits {
  bool available = false;
  TranscendentRefusal refusal = TranscendentRefusal::ComposedDeferred;
  const char* symbol = nullptr;                  // "pi"/"e" quando disponível
  NumericOrigin origin = NumericOrigin::Exact;   // available ⇒ MachineApproximation (rotulado)
  double value = 0.0;                           // aproximação representável na máquina (round-nearest)
  long long requested_digits = 0;               // (§4 do dono) precisão SOLICITADA pelo chamador
  long long effective_digits = 0;               // (§4) efetivamente representada: min(pedido, working)
  unsigned mantissa_bits = 0;                   // proveniência: machine_precision() na fabricação
  std::size_t decimal_digits = 0;               // idem (dígitos decimais distinguisháveis)
  double truncation_error_bound = 0.0;          // resto da série (Leibniz/geométrica): cota rigorosa
  double representation_error = 0.0;            // |double − referência H-dígitos| medido em Q EXATO
  double achieved_error = 0.0;                  // trunc + rep: contém o erro REAL (witness pattern R5)
  const char* method = nullptr;                 // "machin_leibniz" / "series_fatorial"
  const char* rounding = "ieee754-round-nearest";   // modo de arredondamento DECLARADO (§4 do dono)

  // Canal de recusa coerente com available: "" quando aceito (pins comparam por strcmp).
  const char* refusal_name_or_empty() const {
    return available ? "" : transcendent_refusal_name(refusal);
  }
};

// Digits for a BARE pi/e constant; anything else comes back with the named deferral above.
SYMMATH_API TranscendentDigits transcendental_digits(const Expression& expression,
                                                     long long requested_digits);

}  // namespace symmath