// Desigualdades — regras de transformação com pré-condições verificáveis (§3/§4/§5/§11 da spec).
//
// LEI DA CASA (spec §objetivo final): cada regra publica (1) a forma EQUIVALENTE e (2) as
// condições SUFICIENTES de validade em Assumptions — nunca só reescrita de AST. Inversão de
// sentido (relation_reverse) só nasce daqui com sinal ESTABELECIDO pelo SignAnalysis (§13) ou
// por hipótese declarada; sinal indeterminado é RECUSA NOMEADA, jamais silêncio nem palpite.
#include "symmath/inequalities/transformations.hpp"

#include "symmath/core/expression.hpp"
#include "symmath/inequalities/analysis.hpp"

namespace symmath {

namespace {

RuleOutcome refused(FailureKind failure, const char* reason, const InequalityConstraint& echo) {
  RuleOutcome outcome;
  outcome.result.constraints.push_back(echo);   // eco da entrada RECEBIDA (precedência FrontierReport)
  outcome.failure = failure;
  outcome.reason = reason;
  return outcome;
}

RuleOutcome accepted(InequalityConstraint constraint, const char* rule,
                     Assumptions conditions = Assumptions()) {
  RuleOutcome outcome;
  outcome.result.op = LogicalOperator::And;
  outcome.result.constraints.push_back(std::move(constraint));
  outcome.conditions = std::move(conditions);
  outcome.rule = rule;
  return outcome;
}

// Orientação "para cima" (Less/LessEqual/Equal) vs "para baixo" — usada pelas combinações.
bool points_up(Relation relation) {
  return relation == Relation::Less || relation == Relation::LessEqual || relation == Relation::Equal;
}
bool points_down(Relation relation) {
  return relation == Relation::Greater || relation == Relation::GreaterEqual || relation == Relation::Equal;
}

Relation weakest_of(Relation first, Relation second) {
  // Estrito em qualquer posição vence (§2 transitividade mista): < e <= => <.
  if (relation_is_strict(first) || relation_is_strict(second)) {
    if (first == Relation::Less && second == Relation::Less) return Relation::Less;
    if (first == Relation::Greater && second == Relation::Greater) return Relation::Greater;
    // Mistura estrito/não-estrito na MESMA orientação: o estrito domina.
    return relation_is_strict(first) ? first : second;
  }
  return first == Relation::Equal ? second : first;
}

}  // namespace

RuleOutcome transitive_chain(const InequalityConstraint& first, const InequalityConstraint& second) {
  if (!is_valid_constraint(first) || !is_valid_constraint(second))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", first);
  // O meio precisa COINCIDIR estruturalmente: a RHS do primeiro é a LHS do segundo.
  if (first.rhs != second.lhs)
    return refused(FailureKind::InvalidArgument, "middle_term_mismatch", first);
  const Relation r1 = first.relation;
  const Relation r2 = second.relation;
  // igualdade é identidade passante no elo: a=R b, b=c ⇒ a R c.
  if (r1 == Relation::Equal) return accepted(make_constraint(first.lhs, r2, second.rhs), "transitivity");
  if (r2 == Relation::Equal) return accepted(make_constraint(first.lhs, r1, second.rhs), "transitivity");
  // Orientações opostas (< ... > ) NÃO encadeiam: ausência, jamais palpite.
  if (points_up(r1) && points_up(r2))
    return accepted(make_constraint(first.lhs, weakest_of(r1, r2), second.rhs), "transitivity");
  if (points_down(r1) && points_down(r2))
    return accepted(make_constraint(first.lhs, weakest_of(r1, r2), second.rhs), "transitivity");
  return refused(FailureKind::NotSupported, "chain_direction_conflict", first);
}

RuleOutcome add_both_sides(const InequalityConstraint& constraint, const Expression& value) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  if (value.is_null())
    return refused(FailureKind::InvalidArgument, "addend_absent", constraint);
  // §3: a<b ⇔ a+c<b+c em ℝ para TODO c — sem verificação de sinal (prova aditiva).
  const InequalityConstraint result =
      make_constraint(make_add({constraint.lhs, value}), constraint.relation,
                      make_add({constraint.rhs, value}));
  return accepted(result, "add_both_sides");
}

RuleOutcome multiply_both_sides(const InequalityConstraint& constraint, const Expression& multiplier,
                                const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  if (multiplier.is_null())
    return refused(FailureKind::InvalidArgument, "multiplier_absent", constraint);
  const Sign sign = sign_of(multiplier, hypotheses);
  Relation relation = constraint.relation;
  Assumptions conditions;
  if (sign == Sign::Positive) {
    conditions = assumptions({positive(multiplier)});          // condição suficiente PUBLICADA
  } else if (sign == Sign::Negative) {
    // §4: c<0 INVERTE o sentido — inversão legitimada pela condição de sinal estabelecida.
    relation = relation_reverse(relation);
    conditions = assumptions({less(multiplier, number(0))});
  } else if (sign == Sign::Zero) {
    // §4 tabela: c=0 colapsa a estrita (ac=bc) e invalida divisão.
    return refused(FailureKind::InvalidArgument, "zero_multiplier_collapse", constraint);
  } else {
    // Unknown/NonNegative/NonPositive/NonZero: >=0 ainda ADMITE zero (colapso) e <=0 idem;
    // !=0 não dá direção. Sem sinal ESTRITO estabelecido não há regra sonora (§4).
    return refused(FailureKind::NotSupported, "multiplier_sign_unknown", constraint);
  }
  const InequalityConstraint result =
      make_constraint(make_mul({constraint.lhs, multiplier}), relation,
                      make_mul({constraint.rhs, multiplier}));
  return accepted(result, "multiply_both_sides", std::move(conditions));
}

RuleOutcome divide_both_sides(const InequalityConstraint& constraint, const Expression& divisor,
                              const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  if (divisor.is_null())
    return refused(FailureKind::InvalidArgument, "divisor_absent", constraint);
  const Sign sign = sign_of(divisor, hypotheses);
  Relation relation = constraint.relation;
  Assumptions conditions;
  if (sign == Sign::Positive) {
    conditions = assumptions({positive(divisor)});   // positive implica nonzero (domínio da divisão)
  } else if (sign == Sign::Negative) {
    relation = relation_reverse(relation);
    conditions = assumptions({less(divisor, number(0))});
  } else if (sign == Sign::Zero) {
    return refused(FailureKind::InvalidArgument, "zero_divisor", constraint);
  } else {
    return refused(FailureKind::NotSupported, "divisor_sign_unknown", constraint);
  }
  // Quociente como pow(divisor,-1): a mesma aritmética que operator/ já usa na casa.
  const Expression inverse = pow(divisor, -1LL);
  const InequalityConstraint result =
      make_constraint(make_mul({constraint.lhs, inverse}), relation,
                      make_mul({constraint.rhs, inverse}));
  return accepted(result, "divide_both_sides", std::move(conditions));
}

RuleOutcome combine_additive(const InequalityConstraint& first, const InequalityConstraint& second) {
  if (!is_valid_constraint(first) || !is_valid_constraint(second))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", first);
  // §5 soma: exige orientações COMPATÍVEIS (ambas para cima ou ambas para baixo; Equal é neutra).
  const bool both_up = points_up(first.relation) && points_up(second.relation);
  const bool both_down = points_down(first.relation) && points_down(second.relation);
  if (!both_up && !both_down)
    return refused(FailureKind::NotSupported, "orientation_mismatch", first);
  Relation relation = weakest_of(first.relation, second.relation);
  const InequalityConstraint result =
      make_constraint(make_add({first.lhs, second.lhs}), relation,
                      make_add({first.rhs, second.rhs}));
  return accepted(result, "additive_combine");
}

RuleOutcome combine_multiplicative(const InequalityConstraint& first, const InequalityConstraint& second,
                                   const Assumptions& hypotheses) {
  if (!is_valid_constraint(first) || !is_valid_constraint(second))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", first);
  // §5: multiplicação só com SINAIS ESTABELECIDOS e orientações coerentes. Os extremos que
  // precisam ser >=0 são os MENORES de cada elo: para cima são as lhs; para baixo são as rhs
  // (em a>b>=0 o produto sonoro é b·d >= 0, não a·c).
  const bool both_up = points_up(first.relation) && points_up(second.relation);
  const bool both_down = points_down(first.relation) && points_down(second.relation);
  if (!both_up && !both_down)
    return refused(FailureKind::NotSupported, "orientation_mismatch", first);
  const Sign small_first = both_up ? sign_of(first.lhs, hypotheses) : sign_of(first.rhs, hypotheses);
  const Sign small_second = both_up ? sign_of(second.lhs, hypotheses) : sign_of(second.rhs, hypotheses);
  if (!(sign_implies(small_first, Sign::NonNegative) && sign_implies(small_second, Sign::NonNegative)))
    return refused(FailureKind::NotSupported, "sign_premise_missing", first);
  const bool strict = relation_is_strict(first.relation) || relation_is_strict(second.relation);
  const Relation relation =
      both_down ? (strict ? Relation::Greater : Relation::GreaterEqual)
                : (strict ? Relation::Less : Relation::LessEqual);
  const InequalityConstraint result =
      make_constraint(make_mul({first.lhs, second.lhs}), relation,
                      make_mul({first.rhs, second.rhs}));
  // Condições suficientes publicadas: onde o sinal estabelecido é ESTRITO, publicamos positive(...);
  // NonNegative puro não tem predicado próprio em Assumptions hoje (gap documentado — candidato
  // append-only futuro `nonnegative(...)`, registrado em docs/desigualdades.md).
  Assumptions conditions;
  std::vector<Assumption> items;
  if (sign_implies(small_first, Sign::Positive)) items.push_back(positive(both_up ? first.lhs : first.rhs));
  if (sign_implies(small_second, Sign::Positive)) items.push_back(positive(both_up ? second.lhs : second.rhs));
  if (!items.empty()) conditions = Assumptions(std::move(items));
  return accepted(result, "multiplicative_combine", std::move(conditions));
}

}  // namespace symmath