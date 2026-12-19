// =============================================================================
// PROOF ORIGIN — campo APPEND-ONLY de ORIGEM DE VALIDAÇÃO nos Results da casa.
// [SPRINT-2/F1] vocabulário P4 de docs/livros/insights_fundamentos_features.md
// (livros F4 caps 2,9,11 + Def 9.1 do volume de matemática formal).
//
// O QUE ISTO É: metadado tipado sobre peças EXISTENTES — não é uma máquina nova de provas.
// Cada Result publicado pela API carrega QUAL prova (ou ausência dela) validou o conteúdo:
//   * Def 9.1 (F4 cap 9): o checador valida PROVAS, nunca enunciados — logo a origem tem de
//     dizer QUAL prova validou o quê;
//   * "sem prova nada publicado" deixa de ser só política e vira TIPO: um Result sem origem
//     declarada publica Unverified, jamais um valor mais forte do que foi medido.
//
// REGRAS DA CASA PINADAS AQUI (DEC-35 append-only espelhado):
//   1. Valores podem ser ACRESSENTADOS no fim do enum; renumerar/remover exigiria migrar
//      consumidores dos literais publicados — proibido.
//   2. O literal canônico ASCII snake_case existe num PONTO ÚNICO (`proof_origin_name`),
//      igual integração_status_name/failure_matrix: apresentação publica o literal daqui,
//      nunca texto próprio (docs/politica_strings.md — borda de diagnostico).
//   3. Default estrutural = Unverified: campos appended NÃO promovem comportamento antigo
//     (goldens byte-a-byte intactos); a wiring é caso-a-caso onde a casa JÁ prova algo.
//   4.枚举 u8 + getter na borda: bytes mínimos (precedente ROM-PAS-6 dos membros especiais).
// =============================================================================
#pragma once

#include "symmath/core/api.hpp"

namespace symmath {

/// Origem da validação de um Result publicado. Append-only: não renumerar valores.
enum class ProofOrigin : unsigned char {
  Unverified,                  ///< publicado sob condição pendente (= ConditionalUnchecked hoje);
                               ///< default estrutural — ausência de prova alegada como ausência.
  ExactComputation,            ///< aritmética exata decidida (Integer/Rational/Bareiss/canon_rat).
  VerificationBySubstitution,  ///< forma substituída na equação/regra e o resíduo dobrou zero
                               ///< (precedente: gate de resíduo de EDO em ode_exact, oráculo de
                               /// derivação de integrate).
  RewritingProved,             ///< cadeia de reescritas sonoras (motor de rules/equivalent()).
  ExhaustiveEnumeration,       ///< busca finita completa (ex.: trial division de primalidade).
  StructuralInduction,         ///< base+paso verificados até limite declarado (recorrências etc.).
  UserAssumed                  ///< hipótese DECLARADA pelo chamador (Conditions); nunca prova.
};

/// Literal canônico público num único ponto (norma R1: contrato estável, ASCII snake_case).
/// Valor fora do enum devolve "?" — mesma convenção dos *_name() existentes.
SYMMATH_API const char* proof_origin_name(ProofOrigin origin);   // diagnostico

}  // namespace symmath