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
//   * Oscillatory    : ambos os laterais medidos Bounded COM faixa de acumulação provada
//     (accum_bounds presente nos dois LimitResults — só o detector sin/cos de argumento
//     ilimitado do motor de limites emite Bounded com faixa, §3: sem a faixa provada o
//     veredicto NÃO é emitido, por humildade);
//   * Undetermined   : qualquer outro caso — Bounded de UM lado só, Unknown, ou Bounded sem
//     faixa provada (ausência ≠ palpite).
// classify_from_sides separa a LÓGICA da decisão (pura, testável com laterais sintéticos) do
// alcance do motor de limites (medido hoje: sign/piecewise em 0 dão Unknown — ausência nomeada).
#pragma once

#include "symmath/calculus/limit.hpp"   // LimitResult/LimitStatus — reuso integral
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

#include <vector>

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

/**
 * @details Sobrecarga por MEDIÇÕES (status-aware): os laterais são os LimitResults brutos.
 * Ambos Bounded com `accum_bounds` provado nos dois lados ⇒ `Oscillatory` (o motor só emite
 * Bounded com faixa para sin/cos de argumento ilimitado — oscilação provada, não palpite);
 * nos demais casos delega à forma por valores (só `Exists` publica valor; sem medição ⇒ nulo).
 * @return ContinuityClass produzido pela operação.
 */
SYMMATH_API ContinuityClass classify_from_sides(const LimitResult& from_below,
                                                const LimitResult& from_above,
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

// --- Singularidades [C-F19] ---------------------------------------------------
// Fatia declarada: f racional univariada em `variable`. As singularidades
// publicadas sao as raizes do denominador (forma racional canonica de
// split_rat, sem reducao por gcd: inclui buracos removiveis, onde o
// denominador tambem se anula). Raizes via `solve` (dominio Complex,
// Complete, Auto): `complete` so e true com status Complete e sem falha;
// fora da familia racional => recusa nomeada `singularities_not_rational`
// (ex.: tan(x), log(x), exp(x) — polos transcendentais fora desta fatia).
struct SingularitiesReport {
  std::vector<Expression> points;   // raizes do denominador (vazio = nenhuma, se complete)
  bool complete = false;            // conjunto provadamente completo (solve Complete)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;     // motivo nomeado quando houver recusa

  /// True somente quando o conjunto de singularidades é completo e sem falha.
  SYMMATH_API bool resolved() const { return complete && failure == FailureKind::None; }
};

/**
 * @details Singularidades de f em `variable` (raizes do denominador, via solve).
 * @return SingularitiesReport produzido pela operação.
 */
SYMMATH_API SingularitiesReport singularities(const Expression& f, const Expression& variable);

// --- Residuos [C-F20] ---------------------------------------------------------
// Resíduo de f em `point`: coeficiente de (x-point)^{-1} no desenvolvimento
// de Laurent. Fatia declarada: escada de polos de ordem m=1..4 sobre o motor
// de limites existente: Res = (1/(m-1)!) * lim_{x->point} d^{m-1}/dx^{m-1}
// [(x-point)^m f(x)] — o primeiro m cujo limite existe e finito e a ordem
// do polo (limite divergente em m-1 prova ordem >= m). Limite Unknown/
// Bounded => recusa nomeada (nunca palpite); ordem > 4 =>
// `residue_pole_order_above_cap`. n_integrate_contour devolve vazio hoje
// (avaliacao complexa declarada ausente), por isso a rota e a escada de
// limites, nao contorno.
struct ResidueResult {
  Expression value;                 // nulo = nao computado (ausencia nomeada)
  FailureKind failure = FailureKind::NotSupported;
  const char* reason = nullptr;
  unsigned pole_order = 0;          // ordem do polo quando valor publicado (0 = regular)

  SYMMATH_API bool resolved() const { return !value.is_null() && failure == FailureKind::None; }
};

/**
 * @details Resíduo de f em `point` (escada de polos m=1..4 via limit/differentiate).
 * @return ResidueResult produzido pela operação.
 */
SYMMATH_API ResidueResult residue(const Expression& f, const Expression& variable,
                                  const Expression& point);

}  // namespace symmath