// Continuidade em ponto — classificação honesta reusando o motor de limites existente
// (SPRINT-1 F2; docs/livros/insights_analise_escola_features.md P-F; N3 cap 5 §5.1 / S17 cap 11).
//
// Definição-fonte: f é contínua em a ⇔ lim_{x→a} f = f(a). A classificação usa `limit` DUAS vezes
// com DirectionKind::FromBelow/FromAbove (portas já existentes) + avaliação de f(a) por
// substitute+n_evaluate; nenhuma Machinery nova de limites é inventada aqui.
//
// CLASSES e sua HONESTIDADE (I-3 da leitura — veredictos graduados, nunca chute):
//   * Continuous     : laterais coincidem E f(a) existe e coincide — valor publicado;
//   * Removable      : laterais coincidem em L, mas f(a) diverge/ausente (buraco — Ex 11.13);
//   * Jump           : laterais existem e diferem (salto);
//   * Infinite       : algum lateral é ±∞ (polo — 1/x em 0, lados opostos medidos);
//   * Oscillatory    : RESERVADA (append-only): exigir prova de oscilação não existe hoje;
//   * Undetermined   : qualquer outro caso — sin(1/x) em 0 cai AQUI de propósito (o motor declara
//     Bounded nos laterais; "oscilatória" sem prova seria palpite — pin POSITIVO de humildade).
// classify_from_sides separa a LÓGICA da decisão (pura, testável com laterais sintéticos) do
// alcance do motor de limites (medido hoje: sign/piecewise em 0 dão Unknown — ausência nomeada).
#pragma once

#include "symmath/calculus/limit.hpp"   // LimitResult/LimitStatus — reuso integral
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

enum class ContinuityClass { Continuous, Removable, Jump, Infinite, Oscillatory, Undetermined };

/**
 * @details Devolve o literal diagnóstico estável da classe de continuidade indicada.
 * @param kind classe a nomear
 * @return Literal em minúsculas (ex.: "continuous", "jump"); valor fora do enum cai em "undetermined".
 */
SYMMATH_API const char* continuity_class_name(ContinuityClass kind);   // diagnostico

/**
 * @details Decisão pura sobre laterais já medidas, tratando expressão nula como lateral sem medição e valores estendidos ±∞ como infinitos.
 * @return ContinuityClass produzido pela operação.
 * @note Testável independentemente do alcance do motor.
 */
SYMMATH_API ContinuityClass classify_from_sides(const Expression& from_below_value,
                                                const Expression& from_above_value,
                                                const Expression& value_at_point);

struct ContinuityReport {
  ContinuityClass kind = ContinuityClass::Undetermined;
  Expression limit_value;        // quando os laterais concordam com Exists (nulo caso contrário)
  Expression value_at_point;     // f(a) avaliável; NULO = ausente (nunca preenchido com palpite)
  LimitResult from_below;        // laterais medidos: canal de diagnóstico completo
  LimitResult from_above;
  FailureKind failure = FailureKind::None;   // falha estruturada do motor propaga verbatim
  const char* reason = nullptr;              // motivo nomeado quando houver recusa struct
};

/**
 * @details Classifica f em a medindo os dois laterais e f(a).
 * @return ContinuityReport produzido pela operação.
 */
SYMMATH_API ContinuityReport classify_continuity_at(const Expression& f,
                                                    const Expression& variable,
                                                    const Expression& point);

}  // namespace symmath