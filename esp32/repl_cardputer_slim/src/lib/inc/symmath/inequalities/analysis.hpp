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

/// Nome ASCII canônico (borda diagnóstica): "negative", "nonpositive", "zero", ...
SYMMATH_API std::string_view sign_name(Sign sign);

/// Enfraquecimento no lattice de sinais: `sign_implies(known, wanted)` é true quando todo
/// valor com sinal `known` também tem sinal `wanted` (Positive ⇒ NonNegative ⇒ NonPositive?
/// NÃO: NonNegative não implica NonPositive). Regra usada pelas regras multiplicativas para
/// aceitação de um multiplicador positivo (sign_of(c) ⇒ Positive).
SYMMATH_API bool sign_implies(Sign known, Sign wanted);

/// Classificação de sinal de `expression` sob HIPÓTESES declaradas (§13): positive(x)/
/// nonzero(x)/greater(x,0)/less(x,0)/equal(x,0)/real(x) de core/assumptions.hpp alimentam a
/// decisão; racionais são decididos EXATAMENTE (ordem canônica Q); somas/produtos combinam
/// os sinais dos filhos de forma conservadora (mistura de sentidos sem dominância => Unknown).
/// DOMÍNIO: estas regras valem em ℝ (totalidade falha em ℂ — spec §2); operandos Complex
/// devolvem Unknown, jamais ordenação herdados. Sem prova ⇒ Unknown (nunca palpite).
SYMMATH_API Sign sign_of(const Expression& expression, const Assumptions& hypotheses = {});

// --- Verificação por INSTANCIÁÇÃO (missão desigualdades, fase 1b) -------------------------

/// Verdito tri-estado de uma decisão: True_/False_ decididas; Undecided = NÃO decidida
/// (o motivo nomeado em RelationWitness::reason diz por quê — ausência ≠ palpite).
enum class RelationVerdict { True_, False_, Undecided };

SYMMATH_API const char* relation_verdict_name(RelationVerdict verdict);   // diagnostico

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

/// Verifica `relation` (nó cond_* binário) após substituição SIMULTÂNEA das ligações.
/// Camadas de decisão (nesta ordem, primeira que decide vence):
///   1. EXATA — simplifique + evaluator exato (racionais; ângulos notáveis da tabela TRG-03);
///      ambos os lados em ℚ ⇒ compare_values decide (ordem canônica Rational).
///   2. DOUBLE rotulado — avaliador aproximado honesto nos dois lados com folga derivada da
///      config de precisão da máquina; diferença além da folga decide com exact=false.
///   3. AUSÊNCIA — Undecided com motivo nomeado ("ordering_not_decidable",
///      "comparison_within_machine_tolerance", ...). Nunca chute.
SYMMATH_API RelationWitness verify_relation(const Expression& relation,
                                            const std::vector<Replacement>& bindings);

/// Forma tipada (§1): verifica um InequalityConstraint via seu portador AST.
SYMMATH_API RelationWitness verify_constraint(const InequalityConstraint& constraint,
                                              const std::vector<Replacement>& bindings);

}  // namespace symmath