// =============================================================================
// RATIONAL SHAPE — analyze_rational: assintotas + buracos como objeto nomeado
// [SPRINT-2/F2] docs/livros/insights_analise_escola_features.md P-A; S17 cap 11
// (Thm 11.8 polos+lados / Thm 11.12 buraco×polo por termos mínimos / Thm 11.16
//  horizontal por graus / Thm 11.21 oblíqua via divisão polinomial).
//
// Zero máquinas novas: consome a decomposição racional canônica existente
// (limit_detail::split_rat sobre internal/poly_canon), aritmética exata única
// (canon_rat_*/Integer), limit() lateral para certificar lados e a forma FECHADA
// do resto f−L cujas raízes racionais PROVAM cruzamentos da assíntota.
//
// HONESTIDADE ESTRUTURAL (regra I-3 da leitura):
//   * grau m>n NÃO é erro: é RESPOSTA ("nenhuma horizontal", Thm 11.16 parte 3);
//   * varredura de raízes é EXATA por teorema da raíz racional (ENUMERAÇÃO COMPLETA
//     de divisores em Integer, avaliação por Horner exato) — o que sobra além do
//     alcance nomeia a própria completude (RealRootCompleteness), nunca chuta √2;
//   * recusa tipada (canal enum + *_name(), norma da matriz normativa §4) para fora
//     da família quociente-polynomial univariado.
// =============================================================================
#pragma once

#include "symmath/core/api.hpp"

#include <vector>

#include "symmath/core/assumptions.hpp"        // Assumptions viaja com o resultado
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"            // FailureKind em todo resultado estruturado
#include "symmath/core/proof_origin.hpp"       // [SPRINT-2/F1] origem da validação

namespace symmath {

/// Veredito da análise (append-only; canal tipado evita literal na failure_matrix).
enum class RationalShapeVerdict {
  Analyzed,             ///< quociente polynomial univariado analisado; campos publicam a forma
  NotARationalRatio,    ///< entrada fora da família (não é num/den polynomial em uma variável)
  OutOfBudget           ///< orçamento canonico esgotado durante a normalização (ausência honesta)
};

/**
 * @details Devolve o literal diagnóstico estável do veredito de análise racional indicado.
 * @param verdict veredito a nomear
 * @return Literal em snake_case (ex.: "not_a_rational_ratio"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* rational_shape_verdict_name(RationalShapeVerdict verdict);

/// Caso da assíntota HORIZONTAL segundo Thm 11.16 (grau m do numerador vs n do den, na forma
/// REDUZIDA — cancelamento não altera o comportamento em ∞). Append-only.
enum class HorizontalAsymptoteCase {
  Unmeasured,           ///< default: nada medido ainda (recusa/budget)
  ZeroLine,             ///< m < n  => y = 0
  NonzeroConstant,      ///< m == n => y = líder(p)/líder(q)
  NoneByDegree,         ///< m > n  => NENHUMA horizontal (resposta honesta, parte 3 do Teorema)
  SlantReplaces         ///< m == n+1: a oblíqua ocupa o lugar; horizontal fica ausente
};

/**
 * @details Devolve o literal diagnóstico estável do caso de assíntota horizontal indicado.
 * @param k caso a nomear
 * @return Literal em snake_case (ex.: "none_by_degree"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* horizontal_asymptote_case_name(HorizontalAsymptoteCase k);

/// Completude da ENUMERAÇÃO dos zeros reais do denominador reduzido q₁ (Thm 11.8 exige todos
/// os polos para o esboço completo). A varredura é completa POR RAÍZES RACIONAIS (teorema da
/// raíz racional + deflação); quadráticos sem raiz racional são decididos pelo discriminante.
enum class RealRootCompleteness {
  Unknown,                  ///< default: nada decidido (recusa/budget/fora da fatia)
  CompleteRationalSplit,    ///< q₁ fatorou completamente em lineares racionais
  CompleteNoRealRoots,      ///< q₁/quadrático residual com discriminante < 0: ZERO real provado
  IrrationalRealRootsExist, ///< existe zero real IRRACIONAL (discriminante > 0): polos a ±√d
                            ///  existem mas NÃO são enumerados aqui — ausência nomeada, jamais
                            ///  palpite (I-3: informação de ausência > ausência muda)
  ResidualOutOfScanScope    ///< factor residual de grau ≥ 3 sem decisão aqui (fronteira medida)
};

/**
 * @details Devolve o literal diagnóstico estável da completude de enumeração de raízes reais indicada.
 * @param k completude a nomear
 * @return Literal em snake_case (ex.: "complete_rational_split"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* real_root_completeness_name(RealRootCompleteness k);

/// Um BURACO (Thm 11.12): a é raiz comum CANCELADA entre num e den; o ponto
/// (a, p₁(a)/q₁(a)) falta no gráfico — height é o limite provado no buraco.
struct Hole {
  Expression location;   // abscissa a (racional exato)
  Expression height;     // p₁(a)/q₁(a) em aritmética exata (p₁,q₁ = forma reduzida)
};

/// Uma singularidade do tipo ASSÍNTOTA VERTICAL (Thm 11.8): polo de q₁.
struct RationalSingularity {
  Expression location;                 // polo a (racional exato)
  unsigned multiplicity = 1;           // multiplicidade em q₁ (forma REDUZIDA)
  Expression side_above;               // lim_{x→a+} f como Extended (±∞) ou null se não medido
  Expression side_below;               // lim_{x→a-} f como Extended (±∞) ou null se não medido
};

struct RationalShapeReport {
  RationalShapeVerdict verdict = RationalShapeVerdict::NotARationalRatio;
  FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified;   // Analyzed fecha ExactComputation (Q exato)

  std::vector<RationalSingularity> poles;   // assíntotas verticais de q₁ (Thm 11.8)
  std::vector<Hole> holes;                  // buracos de cancelamentos comuns (Thm 11.12)

  HorizontalAsymptoteCase horizontal_case = HorizontalAsymptoteCase::Unmeasured;
  Expression horizontal_asymptote;          // y = ...; NULO quando NoneByDegree/SlantReplaces

  bool slant_present = false;               // m == n+1 (Thm 11.21)
  Expression slant_asymptote;               // y = m·x + c via divisão polinomial exata

  /// Cruzamentos PROVADOS entre o gráfico e a assíntota horizontal/oblíqua L: as raízes
  /// racionais Exatas do RESTO r(x) de (num − L·den) sobre den (f − L = r/den ⟹ f(a)=L
  /// sempre que r(a)=0 e den(a)≠0). Anti-ingenuidade pinada pelo Ex 11.19 do livro:
  /// a assíntota PODE ser cruzada; cada cruzamento publicado é prova por substituição.
  std::vector<Expression> crossings;

  RealRootCompleteness real_root_completeness = RealRootCompleteness::Unknown;
  Assumptions conditions;                   // hipóteses de normalização, se algum dia houver

/**
 * @details Indica se a análise de forma racional foi concluída como quociente polinomial analisado.
 * @note True quando verdict é Analyzed.
 */
  SYMMATH_API bool resolved() const { return verdict == RationalShapeVerdict::Analyzed; }
};

/**
 * @details Face canônica: num/den já dados como expressões polynomial em `variable`.
 * @return RationalShapeReport produzido pela operação.
 */
SYMMATH_API RationalShapeReport analyze_rational(const Expression& numerator,
                                                 const Expression& denominator,
                                                 const Expression& variable);

/**
 * @details Face de expressão única: f é qualquer quociente; a decomposição usa a mesma forma racional canônica do motor de limites (sem segunda verdade sintática).
 * @return RationalShapeReport produzido pela operação.
 */
SYMMATH_API RationalShapeReport analyze_rational(const Expression& ratio,
                                                 const Expression& variable);

}  // namespace symmath