// Desigualdades — análise de sinal e verificação por instanciação (§13 da spec do dono;
// docs/spec_desigualdades.md). SignAnalysis é a DECISÃO FUNDAMENTAL da missão: nenhuma
// inversão de sentido nasce sem condição de sinal ESTABELECIDA aqui ou por hipótese.
#pragma once
#include "symmath/core/api.hpp"

#include <vector>

#include "symmath/algebra/structural.hpp"   // Replacement (ligações {from,to})
#include "symmath/core/assumptions.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/inequalities/inequality.hpp"

namespace symmath {

/// §13 — classificação de sinal. Categorias DISTINTAS de propósito:
/// Negative (<0) ⊂ NonPositive (<=0); Positive (>0) ⊂ NonNegative (>=0); Zero; NonZero (!=0).
/// **Unknown significa que o sistema NÃO conseguiu determinar o sinal** — nunca que a
/// expressão seja matematicamente indeterminada. Unknown é a ausência honesta desta face.
enum class Sign { Negative, NonPositive, Zero, NonNegative, Positive, NonZero, Unknown };

/**
 * @details Retorna o nome ASCII canônico de um sinal.
 * @param sign Sinal a nomear.
 * @return Nome ASCII do sinal, por exemplo "positive" ou "unknown".
 * @note Valor fora do enumerador devolve "unknown".
 */
SYMMATH_API std::string_view sign_name(Sign sign);

/**
 * @details Indica se todo valor com sinal conhecido também tem o sinal desejado.
 * @param known Sinal estabelecido.
 * @param wanted Sinal a verificar.
 * @return true quando `known` implica `wanted` no lattice de sinais.
 * @note Positive implica NonNegative e NonZero; Negative implica NonPositive e NonZero; Zero implica NonNegative e NonPositive. Unknown não implica nenhum sinal, e qualquer sinal implica Unknown.
 */
SYMMATH_API bool sign_implies(Sign known, Sign wanted);

/**
 * @details Classifica o sinal de uma expressão sob hipóteses declaradas.
 * @param expression Expressão a classificar.
 * @param hypotheses Hipóteses declaradas de sinal.
 * @return Sinal estabelecido, ou Unknown quando o sinal não é determinado.
 * @note Sem prova retorna Unknown, nunca um palpite; operandos Complex devolvem Unknown, pois o domínio é real. Racionais são decididos exatamente e somas/produtos combinam os sinais dos filhos de forma conservadora.
 */
SYMMATH_API Sign sign_of(const Expression& expression, const Assumptions& hypotheses = {});

// --- Verificação por INSTANCIÁÇÃO (missão desigualdades, fase 1b) -------------------------

/// Verdito tri-estado de uma decisão: True_/False_ decididas; Undecided = NÃO decidida
/// (o motivo nomeado em RelationWitness::reason diz por quê — ausência ≠ palpite).
enum class RelationVerdict { True_, False_, Undecided };

/**
 * @details Retorna o nome ASCII canônico de um veredicto de relação.
 * @param verdict Veredicto a nomear.
 * @return Nome ASCII do veredicto: "true", "false" ou "undecided".
 * @note Valor fora do enumerador devolve "undecided".
 */
SYMMATH_API const char* relation_verdict_name(RelationVerdict verdict);

/// Witness de UMA verificação. Campos:
///   verdict — o veredicto;
///   exact   — true quando a decisão foi em ℚ (lados dobram em racional exato e a ordem
///             canônica decide); false quando o laço decidiu por double ROTULADO HONESTAMENTE
///             (valores em lhs/rhs são a base approximate — promoção silenciosa é proibida);
///   lhs/rhs — valores numéricos usados na decisão (só significativos quando !exact);
///   reason  — causa NOMEADA quando Undecided (literal canônico da matriz normativa;
///             nullptr fora de recusa).
struct RelationWitness {
  RelationVerdict verdict = RelationVerdict::Undecided;
  bool exact = false;
  double lhs = 0.0;
  double rhs = 0.0;
  const char* reason = nullptr;
};

/**
 * @details Verifica uma relação binária após substituição simultânea das ligações.
 * @param relation Nó relacional binário a verificar.
 * @param bindings Ligações {from,to} aplicadas simultaneamente.
 * @return Witness com veredicto, exatidão e valores usados; Undecided com motivo nomeado quando não decide.
 * @note Decide primeiro exatamente em ℚ e depois por double rotulado (exact=false); nunca chuta.
 */
SYMMATH_API RelationWitness verify_relation(const Expression& relation,
                                            const std::vector<Replacement>& bindings);

/**
 * @details Verifica um InequalityConstraint após substituição simultânea das ligações.
 * @param constraint Constraint tipada a verificar.
 * @param bindings Ligações {from,to} aplicadas simultaneamente.
 * @return Witness da verificação.
 * @note Reusa verify_relation via o nó AST do constraint; constraint inválido devolve Undecided com "relation_expected".
 */
SYMMATH_API RelationWitness verify_constraint(const InequalityConstraint& constraint,
                                              const std::vector<Replacement>& bindings);

// --- Decisão simbólica de desigualdades estritas via prove() (L-INEQ, fatia) -----------------
// decide_strict_inequality(lhs, rhs, assumptions) decide `lhs < rhs` SEM instanciação:
// forma `diff = rhs - lhs` e prova de sinal por prove(diff, Property::Positive,
// assumptions) — o motor conservador de batch 21 (intervalos racionais de sin/cos em
// [-1,1], discriminante de quadrática, potências pares; ver docs/inequalities_redesign.md).
// Positive ⇒ True_; Negative ⇒ False_; Unknown ⇒ Undecided com motivo nomeado
// "strict_sign_not_proved" (Inequalities/NotSupported na matriz normativa) — Unknown NÃO
// é False: ausência honesta, nunca palpite. `lhs > rhs` normaliza-se trocando os lados
// (o chamador chama com (rhs, lhs)); relações não estritas ficam fora desta fatia.
struct StrictInequalityDecision {
  RelationVerdict verdict = RelationVerdict::Undecided;
  const char* reason = nullptr;   // nullptr quando decidida; literal nomeado quando Undecided
};

/**
 * @details Decide `lhs < rhs` por prova de sinal de `rhs - lhs` via `prove()` (sem avaliação double).
 * @param lhs Lado esquerdo da desigualdade estrita.
 * @param rhs Lado direito da desigualdade estrita.
 * @param assumptions Hipóteses sob as quais a prova de sinal é tentada.
 * @return True_ quando `rhs - lhs` é provado positivo; False_ quando provado negativo;
 * Undecided com "strict_sign_not_proved" quando `prove()` devolve Unknown (e com
 * "relation_expected" quando um lado é nulo).
 * @note Conservador por construção: intervalo fechado que toca zero (ex.: `sin(x) < 1`,
 * cuja diferença tem cota inferior 0 não estrita) devolve Undecided, nunca False_.
 */
SYMMATH_API StrictInequalityDecision decide_strict_inequality(const Expression& lhs,
                                                              const Expression& rhs,
                                                              const Assumptions& assumptions = {});

// --- Camada 2: partição por pontos críticos (L-INEQ, docs/inequalities_redesign.md §3) ----
// decide_strict_inequality_by_intervals(lhs, rhs, variable) decide `lhs < rhs`
// REGIÃO A REGIÃO para expressões racionais univariadas: `together(rhs - lhs)`
// vira num/den polinomiais, os zeros de num e de den são pontos críticos via
// solve() da casa (com prova de rootness por substituição; irracionais via
// isolamento Sturm de isolate_real_roots), e o sinal de cada célula aberta
// é decidido por UM ponto racional derivado dos certificados (pontas -1/+1,
// ponto médio (hi_i + lo_{i+1})/2 em ℚ), avaliado exatamente. A resposta
// é a partição completa da reta menos os pontos críticos: cada intervalo
// aberto carrega True_ (lhs < rhs em toda a célula), False_ (falso em toda
// a célula) ou Undecided (amostra não decidível). `complete` só é true
// quando TODAS as células decidem e a partição fecha a reta.
// Fora da família racional univariada (ex.: sin(x) < 1 — trig ainda fora
// desta camada) devolve intervalos vazios com motivo nomeado, nunca
// decisão por amostragem. Relações não estritas ficam fora (estrito só).
struct StrictInequalityInterval {
  Expression lower;  // negative_infinity() na primeira célula; senão ponto crítico exato
  Expression upper;  // positive_infinity() na última célula; senão ponto crítico exato
  RelationVerdict verdict = RelationVerdict::Undecided;
};

struct StrictInequalityIntervalDecision {
  std::vector<StrictInequalityInterval> intervals;  // partição ordenada das células abertas
  std::vector<Expression> critical_points;           // pontos críticos exatos, em ordem
  bool complete = false;                             // todas as células decididas e partição completa
  const char* reason = nullptr;                      // literal nomeado quando !complete / fora da família
};

/**
 * @details Decide `lhs < rhs` por células abertas entre os zeros de `rhs - lhs` (camada de intervalos).
 * @param lhs Lado esquerdo da desigualdade estrita.
 * @param rhs Lado direito da desigualdade estrita.
 * @param variable Variável univariada da partição.
 * @return Partição com veredito por célula aberta; recusa nomeada em `reason` fora da família racional univariada.
 */
SYMMATH_API StrictInequalityIntervalDecision decide_strict_inequality_by_intervals(
    const Expression& lhs, const Expression& rhs, const Expression& variable);

}  // namespace symmath