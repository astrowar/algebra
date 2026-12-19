// Paridade de funções — simetria PROVADA, não palpite (SPRINT-1 F2; docs/livros/
// insights_analise_escola_features.md P-E, pins do S17 cap 3).
//
// Definição-fonte (S17 cap 3): f é PAR ⇔ f(−x)=f(x) IDENTICAMENTE; ÍMPAR ⇔ f(−x)=−f(x);
// toda função racional se decompõe em parte par + parte ímpar (§3.4).
//
// Como se prova aqui (molde da casa, substituto+equivalent):
//   * f(−x) nasce de substitute(f, x→−x) — a MESMA face pública de structural.hpp;
//   * expand achata potências de base composta ((−x)³ → −x³) antes da canonização;
//   * para quocientes, together() recolhe num/den e a identidade vira PRODUTO CRUZADO puramente
//     polinomial (N_B·D_A ≡ N_A·D_B para par; N_B·D_A ≡ −N_A·D_B para ímpar) — domínio onde o
//     poly_canon decide de verdade;
//   * equivalent() publica VERDADE somente sob prova; false aqui significa "não provei", então
//     Neither fica RESERVADO no enum (append-only) até existir canal de decidibilidade completo —
//     ausência informada > ausência muda (I-3 da leitura).
// Transcendentais (sin/cos/exp/tanh...) são opacos ao normalizador hoje: caem em Unknown com
// motivo nomeado, nunca em "nem par nem ímpar" fingindo refutação.
#pragma once

#include <optional>

#include "symmath/core/api.hpp"
#include "symmath/core/assumptions.hpp"   // Assumption even()/odd() — a ponte declaration↔proof
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

// APPEND-ONLY: Nothing foi removido desde a proposta do backlog; Neither existe como lugar
// reservado e NÃO é emitido hoje (ver header: exige canal de decidibilidade que ainda não há).
enum class Parity { Even, Odd, Neither, Unknown };

SYMMATH_API const char* parity_name(Parity parity);   // diagnostico (nomes ASCII estáveis)

struct ParityReport {
  Parity kind = Parity::Unknown;
  bool verified = false;             // true ⇔ a identidade f(±x) foi PROVADA por canonização
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;      // motivo NOMEADO quando kind==Unknown (ausência != mudez)
};

// parity(f, x): classifica a simetria de f em x. Racionais/polinômios fecham em Even/Odd provados
// (pins Ex 11.27/Ex 11.23/Ex 3.3 do gabarito); formas fora do domínio polynomial retornam
// Unknown com reason nomeada ("parity_form_outside_rational_domain" etc.).
SYMMATH_API ParityReport parity(const Expression& f, const Expression& variable);

// Ponte fechada declaration↔proof (S17 cap 3 ↔ predicados Even/Odd de assumptions.hpp): quando a
// paridade está PROVADA e o alvo é a forma que even()/odd() exigem (Fn ABSTRATO), devolve a
// ASSUMPTION correspondente — detection vira FONTE de hipótese declarada. Sujeito concreto ou
// paridade não provada ⇒ nullopt (a fábrica jamais inventa hipótese).
SYMMATH_API std::optional<Assumption> parity_assumption(const ParityReport& report,
                                                        const Expression& subject);

}  // namespace symmath