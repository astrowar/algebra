// Desigualdades — regras de transformação com pré-condições verificáveis (§3/§4/§5/§11 da spec).
//
// LEI DA CASA (spec §objetivo final): cada regra publica (1) a forma EQUIVALENTE e (2) as
// condições SUFICIENTES de validade em Assumptions — nunca só reescrita de AST. Inversão de
// sentido (relation_reverse) só nasce daqui com sinal ESTABELECIDO pelo SignAnalysis (§13) ou
// por hipótese declarada; sinal indeterminado é RECUSA NOMEADA, jamais silêncio nem palpite.
#include "symmath/inequalities/transformations.hpp"

#include "symmath/core/expression.hpp"
#include "symmath/inequalities/analysis.hpp"
#include "internal/poly_canon.hpp"   // aritmética racional canônica (kernel único da casa)
#include "symmath/algebra/simplify.hpp"  // dobra algébrica pós-transformação (canonicalização do lado isolado)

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

// --- Normalização/isolamento afim (§12 transformations/normalize + isolate_variable) --------

namespace {

// Forma linear a·v + b com a ∈ ℚ e b uma EXPRESSÃO-opaca (racional ou subárvore sem a
// variável — parâmetros simbólicos atravessam como constante, espelhando Reduce[...,v]).
struct LinearForm {
  Rational coeff;
  Expression rest;   // nulo = zero
};

bool occurs(const Expression& expression, const Expression& var) {
  if (expression == var) return true;
  for (const Expression& child : expression.args())
    if (occurs(child, var)) return true;
  return false;
}

std::optional<LinearForm> linearize(const Expression& expression, const Expression& var) {
  if (expression.is_null() || var.is_null()) return std::nullopt;
  if (expression == var) return LinearForm{Rational(1), Expression()};
  if (const auto literal = expression.try_rational())
    return LinearForm{Rational(0), expression};
  switch (expression.type()) {
    case NodeType::Add: {
      Rational coeff(0);
      std::vector<Expression> rests;
      for (const Expression& term : expression.args()) {
        const auto part = linearize(term, var);
        if (!part) return std::nullopt;
        coeff = canon_rat_add(coeff, part->coeff);
        if (!part->rest.is_null()) rests.push_back(part->rest);
      }
      LinearForm form;
      form.coeff = coeff;
      form.rest = rests.empty() ? Expression() : make_add(rests);
      return form;
    }
    case NodeType::Mul: {
      // Afim em Q iff NO MÁXIMO UM filho é a variável nua E não há fator-opaco junto dela:
      // produto de dois elos na variável é quadrático; opaco·v tem coeficiente simbólico —
      // ambos fora da classe (recusa honesta, nunca expansão disfarçada).
      Rational scale(1);
      int var_count = 0;
      std::vector<Expression> opaques;
      for (const Expression& factor : expression.args()) {
        if (factor == var) {
          ++var_count;
        } else if (const auto literal = factor.try_rational()) {
          scale = canon_rat_mul(scale, *literal);
        } else if (!occurs(factor, var)) {
          opaques.push_back(factor);   // parâmetro simbólico: constante opaca
        } else {
          return std::nullopt;         // filho contendo a variável que não é ela mesma: não-affine
        }
      }
      if (var_count > 1) return std::nullopt;
      LinearForm form;
      if (var_count == 1) {
        if (!opaques.empty()) return std::nullopt;   // opaco·v: coeficiente fora de Q
        form.coeff = scale;
        form.rest = Expression();
        return form;
      }
      form.coeff = Rational(0);
      if (opaques.empty()) {
        form.rest = Expression();
      } else {
        const Expression opaque_product =
            opaques.size() == 1 ? opaques.front() : make_mul(opaques);
        form.rest = scale.is_one() ? opaque_product
                                   : make_mul({canon_rat_expr(scale), opaque_product});
      }
      return form;
    }
    case NodeType::Pow: {
      const auto args = expression.args();
      if (args.size() != 2) return std::nullopt;
      if (args[0] == var) {
        const auto exponent = args[1].try_rational();
        if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
            exponent->numerator().to_long_long() == 1)
          return LinearForm{Rational(1), Expression()};
        return std::nullopt;   // x², x^(1/2)...: fora do mundo afim
      }
      if (!occurs(args[0], var)) return LinearForm{Rational(0), expression};
      return std::nullopt;
    }
    default:
      // Fn/etc.: sem ocorrência da variável => constante opaca; com ela => transcendingal/não-linear.
      return occurs(expression, var) ? std::nullopt
                                     : std::optional<LinearForm>{LinearForm{Rational(0), expression}};
  }
}

}  // namespace

RuleOutcome normalize_linear(const InequalityConstraint& constraint, const Expression& var) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  if (var.is_null() || var.type() != NodeType::Symbol)
    return refused(FailureKind::InvalidArgument, "variable_not_present", constraint);
  // A variável PRECISA ocorrer na desigualdade: sem ocorrência a regra não se aplica
  // (decisão de constante-vs-constante é papel da verificação por instanciação).
  if (!occurs(constraint.lhs, var) && !occurs(constraint.rhs, var))
    return refused(FailureKind::InvalidArgument, "variable_not_present", constraint);
  const auto left = linearize(constraint.lhs, var);
  const auto right = linearize(constraint.rhs, var);
  if (!left || !right)
    return refused(FailureKind::NotSupported, "non_affine_in_variable", constraint);
  const Rational coefficient = canon_rat_add(left->coeff, canon_rat_neg(right->coeff));
  if (coefficient.is_zero())
    return refused(FailureKind::InvalidArgument, "coefficient_vanishes", constraint);
  Relation relation = coefficient.is_negative() ? relation_reverse(constraint.relation)
                                               : constraint.relation;
  // PROVA DA FORMA ISOLADA (álgebra afim exata): D = L − Rr = a·v + b com a,b ∈ ℚ.
  //   L R Rr  ⇔ a·v + b R 0  (aditividade §3, sem condição de sinal)
  //          ⇔ a·v R −b      (mesma aditividade)
  //          ⇔ v R' ((−b)/a) (divisão por a≠0; inversão se a<0 — sinal MEDIDO em Q pela
  //            ordem canônica Rational antes de qualquer publicação, §4/§13).
  Expression b = Expression();
  if (!left->rest.is_null() && !right->rest.is_null()) {
    b = make_add({left->rest, -right->rest});
  } else if (!left->rest.is_null()) {
    b = left->rest;
  } else if (!right->rest.is_null()) {
    b = -right->rest;
  }
  const Expression inverse = pow(canon_rat_expr(coefficient), -1LL);
  Expression isolated_rhs =
      make_mul({b.is_null() ? number(0) : -b, inverse});
  // Dobra canônica em Q quando a forma fecha em racional (golden legível:
  // 2k+1>0 isola k > -1/2 — MESMO valor que o GT Wolfram medido pelo dono).
  if (const auto folded = simplify(isolated_rhs).try_rational())
    isolated_rhs = canon_rat_expr(*folded);
  Assumptions conditions = assumptions({nonzero(canon_rat_expr(coefficient))});
  RuleOutcome outcome =
      accepted(make_constraint(var, relation, isolated_rhs), "normalize_linear",
               std::move(conditions));
  return outcome;
}

// --- §6 potenciação/radiciação e recíproco; §7 monotonicidade; §8 valor absoluto ------------

RuleOutcome power_odd_exponent(const InequalityConstraint& constraint, long long exponent) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  // Expoente ímpar válido: |n| ímpar >= 1 (n=±1 é identidade; guardas de recursão locais).
  if (exponent == 0 || exponent % 2 == 0 || (exponent < 0 && exponent > -1))
    return refused(FailureKind::InvalidArgument, "exponent_not_odd", constraint);
  // PROVA ESTRUTURAL (spec §6): x↦xⁿ com n ímpar é estritamente crescente EM TODO ℝ —
  // derivada n·x^(n-1) com n-1 par ⇒ ≥0 e nula só em x=0 (ponto isolado: monotonia estrita
  // sobrevive). Bijetiva ⇒ preserva = e ≠ também. Consequência: relação INTACTA,
  // sem condições (domínio ℝ declarado; complexos fora — rota Complex não herda, spec §2).
  const InequalityConstraint result = make_constraint(
      pow(constraint.lhs, exponent), constraint.relation, pow(constraint.rhs, exponent));
  return accepted(result, "power_odd_exponent");
}

RuleOutcome power_even_exponent(const InequalityConstraint& constraint, long long exponent,
                                const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  if (exponent <= 0 || exponent % 2 != 0)
    return refused(FailureKind::InvalidArgument, "exponent_not_even_positive", constraint);
  if (constraint.relation == Relation::NotEqual)
    // a≠b NÃO implica aⁿ≠bⁿ (falta informação de módulo: (-2)²=2²): ausência ≠ palpite.
    return refused(FailureKind::NotSupported, "power_even_requires_nonnegative", constraint);
  // §6: par só sob 0 ≤ menor extremo — NonNegative estabelecido nos DOIS lados menores.
  const Expression lower =
      relation_is_strict(constraint.relation) || constraint.relation == Relation::Less ||
              constraint.relation == Relation::LessEqual
          ? constraint.lhs
          : constraint.rhs;
  const Sign lower_sign = sign_of(lower, hypotheses);
  const Sign other_sign = sign_of(lower == constraint.lhs ? constraint.rhs : constraint.lhs, hypotheses);
  if (!(sign_implies(lower_sign, Sign::NonNegative) &&
        sign_implies(other_sign, Sign::NonNegative)))
    return refused(FailureKind::NotSupported, "power_even_requires_nonnegative", constraint);
  const InequalityConstraint result = make_constraint(
      pow(constraint.lhs, exponent), constraint.relation, pow(constraint.rhs, exponent));
  // Condição publicada quando o NonNegative veio de hipótese estrita (positive): gap do
  // vocabulário nonnegative registrado em docs/desigualdades.md.
  Assumptions conditions;
  std::vector<Assumption> items;
  if (sign_implies(lower_sign, Sign::Positive)) items.push_back(positive(lower));
  if (sign_implies(other_sign, Sign::Positive))
    items.push_back(positive(lower == constraint.lhs ? constraint.rhs : constraint.lhs));
  if (!items.empty()) conditions = Assumptions(std::move(items));
  return accepted(result, "power_even_exponent", std::move(conditions));
}

RuleOutcome reciprocal_transform(const InequalityConstraint& constraint,
                                 const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  const Sign left_sign = sign_of(constraint.lhs, hypotheses);
  const Sign right_sign = sign_of(constraint.rhs, hypotheses);
  if (constraint.relation == Relation::Equal) {
    // a=b ⇒ 1/a=1/b (ambos não-nulos bastam; a hipótese Positive cobre o domínio).
    if (!(sign_implies(left_sign, Sign::NonZero) && sign_implies(right_sign, Sign::NonZero)))
      return refused(FailureKind::NotSupported, "reciprocal_sign_premise_missing", constraint);
    const InequalityConstraint result = make_constraint(
        pow(constraint.lhs, -1LL), Relation::Equal, pow(constraint.rhs, -1LL));
    return accepted(result, "reciprocal_transform");
  }
  // §6: decrescente EM cada componente — exige Positive (não basta NonZero: cruzar o zero
  // destrói a ordem) nos DOIS lados.
  if (!(sign_implies(left_sign, Sign::Positive) && sign_implies(right_sign, Sign::Positive)))
    return refused(FailureKind::NotSupported, "reciprocal_sign_premise_missing", constraint);
  const InequalityConstraint result = make_constraint(
      pow(constraint.lhs, -1LL), relation_reverse(constraint.relation),
      pow(constraint.rhs, -1LL));
  Assumptions conditions = assumptions({positive(constraint.lhs), positive(constraint.rhs)});
  return accepted(result, "reciprocal_transform", std::move(conditions));
}

RuleOutcome exp_monotone(const InequalityConstraint& constraint) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  // §7 catálogo: eˣ é estritamente crescente E injetora em ℝ (derivada eˣ > 0 sempre —
  // eˣ>0 já está no SignAnalysis da casa). Preserva toda relação, incondicional.
  const InequalityConstraint result = make_constraint(
      exp(constraint.lhs), constraint.relation, exp(constraint.rhs));
  return accepted(result, "exp_monotone");
}

RuleOutcome absolute_value_expansion(const InequalityConstraint& constraint,
                                     const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, "constraint_invalid", constraint);
  // Padrão: Fn(Abs,{arg}) R q. Qualquer outro padrão => recusa nomeada (porta fechada).
  const Expression& lhs = constraint.lhs;
  if (lhs.is_null() || lhs.type() != NodeType::Fn || lhs.fn_kind() != FnKind::Abs ||
      lhs.args().size() != 1)
    return refused(FailureKind::InvalidArgument, "abs_pattern_expected", constraint);
  const Expression arg = lhs.args()[0];
  const Expression radius = constraint.rhs;
  // Raio negativo canônico: literal dobra em-Q (-3 limpo, não mul(-1,3)); simbólico segue
  // como negação estrutural (ausência de dobra nunca é fingida).
  Expression neg_radius;
  if (const auto literal = radius.try_rational())
    neg_radius = canon_rat_expr(canon_rat_neg(*literal));
  else
    neg_radius = -radius;
  switch (constraint.relation) {
    case Relation::Less:
    case Relation::LessEqual: {
      // |x| < r ⇔ −r < x ∧ x < r — EQUIVALENTE para TODO r real: caso r<=0 colapsa os
      // dois lados (|x|<r falso; a janela −r<x<r vazia quando r<=0). Análise de casos
      // estrutural = prova registrada (spec §8, transformações-chave r>=0 generalizadas).
      InequalitySystem system;
      system.op = LogicalOperator::And;
      system.constraints.push_back(make_constraint(neg_radius, constraint.relation, arg));
      system.constraints.push_back(make_constraint(arg, constraint.relation, radius));
      RuleOutcome outcome;
      outcome.result = system;
      outcome.rule = "absolute_value_expansion";
      return outcome;
    }
    case Relation::Greater:
    case Relation::GreaterEqual: {
      // |x| > r ⇔ x < −r ∨ x > r — idem ∀r (r<=0: ambos verdadeiros — união cobre ℝ).
      InequalitySystem system;
      system.op = LogicalOperator::Or;
      system.constraints.push_back(make_constraint(arg, relation_reverse(constraint.relation),
                                                  neg_radius));
      system.constraints.push_back(make_constraint(arg, constraint.relation, radius));
      RuleOutcome outcome;
      outcome.result = system;
      outcome.rule = "absolute_value_expansion";
      return outcome;
    }
    case Relation::Equal:
    case Relation::NotEqual: {
      // |x| = r só equivale a (x=r ∨ x=−r) com r >= 0 ESTABELECIDO: r<0 quebra (medido:
      // |x|=−2 falso vs x=−2∨x=2 verdadeiro em x=2). Sem NonNegative(radius) => recusa.
      if (!sign_implies(sign_of(radius, hypotheses), Sign::NonNegative))
        return refused(FailureKind::NotSupported, "sign_premise_missing", constraint);
      InequalitySystem system;
      system.op = constraint.relation == Relation::Equal ? LogicalOperator::Or
                                                         : LogicalOperator::And;
      system.constraints.push_back(make_constraint(arg, Relation::Equal, radius));
      system.constraints.push_back(make_constraint(arg, Relation::Equal, neg_radius));
      if (constraint.relation == Relation::NotEqual) {
        // |x| != r com r>=0: negação do Or => AND das negações (De Morgan).
        system.constraints[0] = make_constraint(arg, Relation::NotEqual, radius);
        system.constraints[1] = make_constraint(arg, Relation::NotEqual, neg_radius);
      }
      RuleOutcome outcome;
      outcome.result = system;
      outcome.rule = "absolute_value_expansion";
      return outcome;
    }
  }
  return refused(FailureKind::NotSupported, "abs_pattern_expected", constraint);
}

}  // namespace symmath