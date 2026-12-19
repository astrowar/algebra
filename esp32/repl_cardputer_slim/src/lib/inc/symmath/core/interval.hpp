// interval.hpp — [F5] Aritmética intervalar EXATA sobre extremos racionais (spec §7).
// Decisão de design que serve a disciplina da casa: com extremos em Q, soma/produto/divisão são
// COMPOSTIÇÕES FINITAS DE EXTREMOS — fecham exatas em canon_rat_* SEM arredondamento direcionado
// algum (o intervalo-contêiner é literalmente o conjunto, não uma aproximação dele). O que sai de
// Q (√ de não-quadrado-perfeito) é RECUSA NOMEADA — jamais aproximação silenciosa (§6/§10 da spec;
// "ausência ≠ palpite"). Vínculo vivo com o módulo: witnesses [lo,hi] de numeric/roots.cpp são
// pares ordenados exatos — este tipo os dá operação e relations sem segunda verdade aritmética.
#pragma once

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

#include <optional>

namespace symmath {

enum class IntervalRefusal {
  Accepted,
  OrdemInvalida,          // lower > upper: o par NÃO é um conjunto válido
  ZeroNoIntervalo,        // divisão por intervalo contendo 0: inválido por construção
  RaizNaoPerfeita,        // √ de extremo não quadrado-perfeito: sairia de Q
};

SYMMATH_API const char* interval_refusal_name(IntervalRefusal refusal);

class RationalInterval {
 public:
  SYMMATH_API RationalInterval() = default;                       // ponto zero [0,0]
  /* Construção VALIDADA: ordem inválida devolve AUSÊNCIA tipada — o INVARIANTE do tipo é que ele
   * nunca existe mal-formado (fábrica recusa em vez de armazenar contradição). O motivo nomeado
   * vem de interval_order_valid quando o chamador quer diagnosticar. */
  SYMMATH_API static std::optional<RationalInterval> build(Rational lower, Rational upper);

  SYMMATH_API const Rational& lower() const { return lower_; }
  SYMMATH_API const Rational& upper() const { return upper_; }
  SYMMATH_API bool is_point() const { return lower_ == upper_; }   // degenerado == ponto exato

  // ===== Operações FECHADAS em Q (sompre sonoras: resultado ⊇ conjunto verdadeiro, PROVADO por
  // composição finita de extremos — nenhum passo avalia número irracional). =====================
  SYMMATH_API RationalInterval add(const RationalInterval& other) const;
  SYMMATH_API RationalInterval sub(const RationalInterval& other) const;   // a − B = a + (−B)
  SYMMATH_API RationalInterval mul(const RationalInterval& other) const;   // mínimo/máximo dos 4 produtos
  SYMMATH_API RationalInterval neg() const;
  SYMMATH_API RationalInterval scale(const Rational& factor) const;
  // Divisão exige divisor SEM zero no interior/limite — caso contrário ausência nomeada.
  SYMMATH_API std::optional<RationalInterval> div(const RationalInterval& other) const;
  // Potência inteira n≥0 por produto repetido fechado (n=0 → ponto 1; n impar preserva sinal).
  SYMMATH_API std::optional<RationalInterval> pow(long long exponent) const;
  // √ extremo-a-extremo SONORA só quando ambos os extremos são quadrados perfeitos; fora disso,
  // recusa nomeada (o resultado sairia de Q — v1 não approximationa domínios, ruling do dono).
  SYMMATH_API std::optional<RationalInterval> sqrt() const;

  // ===== Relations exatas (decidíveis em Q, sem epsilon). =======================================
  SYMMATH_API bool disjoint(const RationalInterval& other) const;       // b < c ou d < a
  SYMMATH_API bool overlaps(const RationalInterval& other) const;
  SYMMATH_API std::optional<RationalInterval> intersection(const RationalInterval& other) const;
  SYMMATH_API bool contains(const Rational& point) const;               // l ≤ x ≤ u exato

 private:
  Rational lower_, upper_;
};

// Diagnóstico da fábrica: false quando upper < lower (motivo = OrdemInvalida).
SYMMATH_API bool interval_order_valid(const Rational& lower, const Rational& upper);

}  // namespace symmath