// Canal de erro por parâmetro `err` — a forma de reportar entrada inválida de USUÁRIO
// sem exceção e sem trap (decisão do dono, dez/2026).
//
// Regra da casa: quem chama uma face com `ErrorInfo* err` valida ANTES de chamar quando
// sabe o motivo; a face, ao recusar, preenche `*err` (kind tipado + reason estático) e
// devolve o valor de ausência da sua assinatura (Expression() / result com failure / false).
// `err == nullptr` é permitido: a recusa segue honesta, só não é coletada.
// reject() (core/trap.hpp) reserva-se a invariantes de PROGRAMAÇÃO — nunca a entrada do
// usuário. Faces com result struct próprio (SeriesData, IntegrationResult, SolutionSet)
// já coletam em `failure`/`refusal`; ErrorInfo é o canal das faces de retorno nu.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

struct ErrorInfo {
  FailureKind kind = FailureKind::None;  // None = sem erro coletado
  const char* reason = nullptr;           // literal estático nomeando a recusa (diagnóstico)

  [[nodiscard]] bool ok() const { return kind == FailureKind::None; }
};

// Preenche *err e devolve false (para `if (!fail(err, ...)) return ...;`). Com err==nullptr
// apenas devolve false — a recusa continua honesta, sem coleta.
inline bool fail(ErrorInfo* err, FailureKind kind, const char* reason) {
  if (err != nullptr) {
    err->kind = kind;
    err->reason = reason;
  }
  return false;
}

}  // namespace symmath
