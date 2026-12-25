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

/**
 * @details Retorna o nome diagnóstico de um IntervalRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* interval_refusal_name(IntervalRefusal refusal);

class RationalInterval {
 public:
  /**
   * @details Cria o ponto zero [0, 0].
   */
  SYMMATH_API RationalInterval() = default;                       // ponto zero [0,0]
  /**
   * @details Constrói um intervalo validado por ordem.
   * @param lower Limite inferior.
   * @param upper Limite superior.
   * @return Intervalo; nullopt quando upper < lower.
   */
  SYMMATH_API static std::optional<RationalInterval> build(Rational lower, Rational upper);

  /**
   * @details Retorna o limite inferior.
   * @return Limite inferior racional.
   */
  SYMMATH_API const Rational& lower() const { return lower_; }
  /**
   * @details Retorna o limite superior.
   * @return Limite superior racional.
   */
  SYMMATH_API const Rational& upper() const { return upper_; }
  /**
   * @details Testa se o intervalo é um ponto.
   * @return true quando lower == upper.
   */
  SYMMATH_API bool is_point() const { return lower_ == upper_; }   // degenerado == ponto exato

  /**
   * @details Soma dois intervalos pela composição finita de extremos.
   * @param other Intervalo somado.
   * @return Intervalo soma, contendo toda soma do conjunto.
   */
  SYMMATH_API RationalInterval add(const RationalInterval& other) const;
  /**
   * @details Subtrai outro intervalo por negação e soma.
   * @param other Intervalo subtraído.
   * @return Diferença de intervalos.
   */
  SYMMATH_API RationalInterval sub(const RationalInterval& other) const;   // a − B = a + (−B)
  /**
   * @details Multiplica dois intervalos pelo mínimo e máximo dos quatro produtos.
   * @param other Intervalo multiplicado.
   * @return Produto de intervalos.
   */
  SYMMATH_API RationalInterval mul(const RationalInterval& other) const;   // mínimo/máximo dos 4 produtos
  /**
   * @details Nega o intervalo invertendo os extremos.
   * @return Intervalo negado.
   */
  SYMMATH_API RationalInterval neg() const;
  /**
   * @details Escala o intervalo por um fator racional.
   * @param factor Fator escalar.
   * @return Intervalo escalado.
   */
  SYMMATH_API RationalInterval scale(const Rational& factor) const;
  /**
   * @details Divide por outro intervalo sem zero.
   * @param other Divisor.
   * @return Quociente; nullopt quando o divisor contém zero.
   */
  SYMMATH_API std::optional<RationalInterval> div(const RationalInterval& other) const;
  /**
   * @details Eleva o intervalo a potência inteira não negativa por produto repetido.
   * @param exponent Expoente.
   * @return Potência; ponto 1 para expoente zero; nullopt para expoente negativo.
   */
  SYMMATH_API std::optional<RationalInterval> pow(long long exponent) const;
  /**
   * @details Calcula a raiz extremo a extremo quando ambos são quadrados perfeitos.
   * @return Raiz do intervalo; nullopt quando algum extremo não é quadrado perfeito.
   */
  SYMMATH_API std::optional<RationalInterval> sqrt() const;

  /**
   * @details Testa se os intervalos são disjuntos.
   * @param other Intervalo comparado.
   * @return true quando não compartilham ponto.
   */
  SYMMATH_API bool disjoint(const RationalInterval& other) const;       // b < c ou d < a
  /**
   * @details Testa se os intervalos se sobrepõem.
   * @param other Intervalo comparado.
   * @return true quando compartilham pelo menos um ponto.
   */
  SYMMATH_API bool overlaps(const RationalInterval& other) const;
  /**
   * @details Calcula a interseção de dois intervalos.
   * @param other Intervalo intersectado.
   * @return Interseção; nullopt quando vazia.
   */
  SYMMATH_API std::optional<RationalInterval> intersection(const RationalInterval& other) const;
  /**
   * @details Testa se um ponto pertence ao intervalo, limites inclusos.
   * @param point Ponto consultado.
   * @return true quando lower <= point <= upper.
   */
  SYMMATH_API bool contains(const Rational& point) const;               // l ≤ x ≤ u exato

 private:
  Rational lower_, upper_;
};

/**
 * @details Testa se a ordem dos limites é válida.
 * @param lower Limite inferior.
 * @param upper Limite superior.
 * @return false quando upper < lower.
 */
SYMMATH_API bool interval_order_valid(const Rational& lower, const Rational& upper);

}  // namespace symmath