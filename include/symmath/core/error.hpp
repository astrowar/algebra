// Erro tipado + retorno inteligente por variante — o canal de recusa das faces de
// entrada do usuário (decisão do dono, dez/2026).
//
// Modelo da casa (três canais, sem Expression() nulo):
//   * std::optional<T> — VERIFICAÇÃO/teste (try_rational, lookups): ausência não é erro;
//   * Result<T>        — valor OU erro previsível de entrada (Result<T> = variant<T, Error>);
//   * Expression() nulo — PROIBIDO como sentinela: ausência em face Result vira
//     Error{FailureKind::NotSupported, reason}; em face de verificação, std::nullopt.
// Quem chama uma face Result discrimina o caso — não há null object circulando como se
// fosse valor. Faces com result struct próprio (SeriesData, IntegrationResult, …) já
// coletam em `failure`/`refusal` e não migram para cá. reject() (core/trap.hpp) reserva-se
// a invariantes de PROGRAMAÇÃO — nunca a entrada do usuário.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/failure_enums.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/trap.hpp"  // reject() nos helpers de pré-condição

#include <optional>
#include <variant>

namespace symmath {

struct Error {
  FailureKind kind = FailureKind::InvalidArgument;  // causa tipada da recusa
  // Motivo fino como ENUM (failure_detail.hpp): a conversao para texto e da UI.
  // Nenhum literal de erro vive na lib — o valor aqui e' a fonte unica do motivo.
  FailureDetail detail = FailureDetail::None;
};

// Retorno inteligente: valor OU erro, discriminado pelo tipo. Convenção da casa
// (failure.hpp): `Result` para todo resultado estruturado novo.
template <typename T>
using Result = std::variant<T, Error>;

// Três desfechos — valor, ausência (verificação: std::nullopt) ou erro previsível:
// quando uma face tem os três, usa-se a variante, nunca Expression() nulo nem
// colapso de dois desfechos em um canal só.
template <typename T>
using MaybeResult = std::variant<std::optional<T>, Error>;

/**
 * @details Testa se um Result contém o valor.
 * @param r Resultado examinado.
 * @return true quando o valor está presente.
 */
template <typename T>
[[nodiscard]] inline bool ok(const Result<T>& r) {
  return std::holds_alternative<T>(r);
}

/**
 * @details Testa se um MaybeResult contém o canal de verificação.
 * @param r Resultado examinado.
 * @return true quando o canal std::optional está presente.
 */
template <typename T>
[[nodiscard]] inline bool ok(const MaybeResult<T>& r) {
  return std::holds_alternative<std::optional<T>>(r);
}

/**
 * @details Extrai o erro de um Result de falha.
 * @param r Resultado examinado.
 * @return O erro contido.
 * @note Pré-condição de programação: só chamar quando !ok(r).
 */
template <typename T>
[[nodiscard]] inline const Error& error_of(const Result<T>& r) {
  // Pré-condição de PROGRAMAÇÃO: só chamar quando !ok(r). Violação é invariante quebrada
  // do chamador, não erro de usuário — trap (core/trap.hpp).
  if (ok(r)) reject("error_of: chamada sobre resultado ok — invariante do chamador");
  return std::get<Error>(r);
}

/**
 * @details Extrai o erro de um MaybeResult de falha.
 * @param r Resultado examinado.
 * @return O erro contido.
 * @note Pré-condição de programação: só chamar quando !ok(r).
 */
template <typename T>
[[nodiscard]] inline const Error& error_of(const MaybeResult<T>& r) {
  if (ok(r)) reject("error_of: chamada sobre resultado ok — invariante do chamador");
  return std::get<Error>(r);
}

/**
 * @details Extrai o valor de um Result de sucesso.
 * @param r Resultado examinado.
 * @return O valor contido.
 * @note Pré-condição de programação: só chamar quando ok(r).
 */
template <typename T>
[[nodiscard]] inline const T& value_of(const Result<T>& r) {
  if (!ok(r)) reject("value_of: chamada sobre resultado de erro — invariante do chamador");
  return std::get<T>(r);
}

}  // namespace symmath
