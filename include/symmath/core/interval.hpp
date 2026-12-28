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
#include "symmath/core/failure.hpp"
#include "symmath/core/rational_value.hpp"

#include <optional>

namespace symmath {

enum class IntervalRefusal {
  Accepted,
  OrdemInvalida,          // lower > upper: o par NÃO é um conjunto válido
  ZeroNoIntervalo,        // divisão por intervalo contendo 0: inválido por construção
  RaizNaoPerfeita,        // √ de extremo não quadrado-perfeito: sairia de Q
  // APPEND-ONLY (T-17): valores 0..3 acima sao estaveis; novos motivos so no fim.
  ExpoenteNegativo,       // pow com expoente negativo: pode abrir fora de Q (1/x^n)
  ExpoenteAcimaDoTeto,    // pow acima de kPowExponentCap: teto/orcamento (FailureKind::BudgetExhausted)
  InterseccaoVazia        // interseccao de intervalos disjuntos: ausencia provada, nao falha
};

/**
 * @details Retorna o nome diagnóstico de um IntervalRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* interval_refusal_name(IntervalRefusal refusal);

/**
 * @details Mapeia um IntervalRefusal para o FailureKind canonico (E-01).
 * @param refusal Motivo consultado.
 * @return FailureKind correspondente: teto de pow -> BudgetExhausted;
 * ordem/zero/expoente negativo -> InvalidArgument; raiz fora de Q -> NotSupported;
 * Accepted e InterseccaoVazia (ausencia provada, nao falha) -> None.
 */
SYMMATH_API FailureKind interval_refusal_failure_kind(IntervalRefusal refusal);

struct IntervalResult;  // definido apos RationalInterval (contem std::optional<RationalInterval>)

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
   * @details Fabrica validada que nomeia a recusa (T-17); `build` e sua projecao.
   * @param lower Limite inferior.
   * @param upper Limite superior.
   * @return IntervalResult com o intervalo, ou IntervalRefusal::OrdemInvalida.
   */
  SYMMATH_API static IntervalResult build_report(Rational lower, Rational upper);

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

  /**
   * @details Versao com recusa nomeada de div() (T-17); div() e sua projecao em .value.
   * @param other Divisor.
   * @return IntervalResult: ZeroNoIntervalo quando o divisor contem zero.
   */
  SYMMATH_API IntervalResult div_report(const RationalInterval& other) const;
  /**
   * @details Versao com recusa nomeada de pow() (T-17); pow() e sua projecao em .value.
   * @param exponent Expoente.
   * @return IntervalResult: ExpoenteNegativo / ExpoenteAcimaDoTeto (BudgetExhausted).
   */
  SYMMATH_API IntervalResult pow_report(long long exponent) const;
  /**
   * @details Versao com recusa nomeada de sqrt() (T-17); sqrt() e sua projecao em .value.
   * @return IntervalResult: RaizNaoPerfeita quando algum extremo nao e quadrado perfeito.
   */
  SYMMATH_API IntervalResult sqrt_report() const;
  /**
   * @details Versao com recusa nomeada de intersection() (T-17); intersection() e sua projecao.
   * @param other Intervalo intersectado.
   * @return IntervalResult: InterseccaoVazia quando disjuntos.
   */
  SYMMATH_API IntervalResult intersection_report(const RationalInterval& other) const;

 private:
  Rational lower_, upper_;
};

// T-17: resultado estruturado das operacoes intervalares falliveis. Invariante:
// value presente <=> refusal == Accepted (e failure == None); em recusa, value e
// std::nullopt e `refusal` nomeia o motivo (o optional legado e projecao de .value).
struct IntervalResult {
  std::optional<RationalInterval> value;
  IntervalRefusal refusal = IntervalRefusal::Accepted;
  FailureKind failure = FailureKind::None;
  /**
   * @details Testa se o resultado carrega um intervalo.
   * @return true quando refusal e Accepted e value esta presente.
   */
  bool accepted() const { return refusal == IntervalRefusal::Accepted && value.has_value(); }
  /**
   * @details Testa se a operacao recusou.
   * @return true quando nao accepted().
   */
  bool refused() const { return !accepted(); }
};


/**
 * @details Testa se a ordem dos limites é válida.
 * @param lower Limite inferior.
 * @param upper Limite superior.
 * @return false quando upper < lower.
 */
SYMMATH_API bool interval_order_valid(const Rational& lower, const Rational& upper);

}  // namespace symmath