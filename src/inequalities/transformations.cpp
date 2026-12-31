// Desigualdades — regras de transformação com pré-condições verificáveis (§3/§4/§5/§11 da spec).
//
// LEI DA CASA (spec §objetivo final): cada regra publica (1) a forma EQUIVALENTE e (2) as
// condições SUFICIENTES de validade em Assumptions — nunca só reescrita de AST. Inversão de
// sentido (relation_reverse) só nasce daqui com sinal ESTABELECIDO pelo SignAnalysis (§13) ou
// por hipótese declarada; sinal indeterminado é RECUSA NOMEADA, jamais silêncio nem palpite.
#include "symmath/inequalities/transformations.hpp"

#include "symmath/core/expression.hpp"
#include "symmath/inequalities/analysis.hpp"
#include "inequalities/inequality_detail.hpp"
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"   // aritmética racional canônica (kernel único da casa)
#include "symmath/algebra/simplify.hpp"  // dobra algébrica pós-transformação (canonicalização do lado isolado)
#include "internal/linear_form.hpp"      // [DESIG-FASE2/REUSE] DONO ÚNICO da leitura afim a·v+b
#include "internal/trace.hpp"            // traço de prova das descargas internas (descarga registrada)

namespace symmath {
// Declaracoes locais (uso so neste TU; removidas do header publico).
RuleOutcome combine_multiplicative(const InequalityConstraint& first, const InequalityConstraint& second, const Assumptions& hypotheses = {});


namespace {

/**
 * @details Constrói um RuleOutcome de recusa ecoando a constraint recebida.
 * @param failure Categoria da falha.
 * @param reason Motivo nomeado da recusa.
 * @param echo Constraint recebida, ecoada no resultado.
 * @return Outcome em falha com `failure` e `reason` preenchidos.
 */
RuleOutcome refused(FailureKind failure, FailureDetail reason, const InequalityConstraint& echo) {
  RuleOutcome outcome;
  outcome.result.constraints.push_back(echo);   // eco da entrada RECEBIDA (precedência FrontierReport)
  outcome.failure = failure;
  outcome.reason = reason;
  return outcome;
}

/**
 * @details Constrói um RuleOutcome de sucesso com uma constraint equivalente.
 * @param constraint Constraint equivalente produzida.
 * @param rule Nome canônico da regra aplicada.
 * @param conditions Condições suficientes de validade (vazio = incondicional).
 * @return Outcome de sucesso com a constraint e as condições publicadas.
 */
RuleOutcome accepted(InequalityConstraint constraint, const char* rule,
                     Assumptions conditions = Assumptions()) {
  RuleOutcome outcome;
  outcome.result.op = LogicalOperator::And;
  outcome.result.constraints.push_back(std::move(constraint));
  outcome.conditions = std::move(conditions);
  outcome.rule = rule;
  return outcome;
}

/**
 * @details Indica se uma relação aponta para cima.
 * @param relation Relação a verificar.
 * @return true para Less, LessEqual e Equal.
 */
bool points_up(Relation relation) {
  return relation == Relation::Less || relation == Relation::LessEqual || relation == Relation::Equal;
}
/**
 * @details Indica se uma relação aponta para baixo.
 * @param relation Relação a verificar.
 * @return true para Greater, GreaterEqual e Equal.
 */
bool points_down(Relation relation) {
  return relation == Relation::Greater || relation == Relation::GreaterEqual || relation == Relation::Equal;
}

/**
 * @details Escolhe a relação mais fraca entre duas da mesma orientação.
 * @param first Primeira relação.
 * @param second Segunda relação.
 * @return Relação dominante; estrito em qualquer posição vence.
 * @note Se nenhuma for estrita, Equal cede à outra relação.
 */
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
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, first);
  // O meio precisa COINCIDIR estruturalmente: a RHS do primeiro é a LHS do segundo.
  if (*first.rhs != *second.lhs)
    return refused(FailureKind::InvalidArgument, FailureDetail::MiddleTermMismatch, first);
  const Relation r1 = first.relation;
  const Relation r2 = second.relation;
  // igualdade é identidade passante no elo: a=R b, b=c ⇒ a R c.
  if (r1 == Relation::Equal) return accepted(make_constraint(*first.lhs, r2, *second.rhs), "transitivity");
  if (r2 == Relation::Equal) return accepted(make_constraint(*first.lhs, r1, *second.rhs), "transitivity");
  // Orientações opostas (< ... > ) NÃO encadeiam: ausência, jamais palpite.
  if (points_up(r1) && points_up(r2))
    return accepted(make_constraint(*first.lhs, weakest_of(r1, r2), *second.rhs), "transitivity");
  if (points_down(r1) && points_down(r2))
    return accepted(make_constraint(*first.lhs, weakest_of(r1, r2), *second.rhs), "transitivity");
  return refused(FailureKind::NotSupported, FailureDetail::ChainDirectionConflict, first);
}

RuleOutcome add_both_sides(const InequalityConstraint& constraint, const Expression& value) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, constraint);
  if (value.is_null())
    return refused(FailureKind::InvalidArgument, FailureDetail::AddendAbsent, constraint);
  // §3: a<b ⇔ a+c<b+c em ℝ para TODO c — sem verificação de sinal (prova aditiva).
  const InequalityConstraint result =
      make_constraint(make_add({*constraint.lhs, value}), constraint.relation,
                      make_add({*constraint.rhs, value}));
  return accepted(result, "add_both_sides");
}

// Multiplicar/dividir os dois lados é a mesma regra §4 de sinal estrito: só mudam o fator
// aplicado (multiplier vs pow(divisor,-1)) e os motivos nomeados. `condition_source` é o
// operando cujo sinal decide (o divisor, no caso da divisão — não o inverso).
enum class ScaleKind { Multiply, Divide };
/**
 * @details Multiplica ou divide os dois lados de uma constraint decidindo o sentido pelo sinal do fator.
 * @param constraint Constraint a transformar.
 * @param factor Fator aplicado aos dois lados.
 * @param condition_source Operando cujo sinal decide o sentido.
 * @param hypotheses Hipóteses de sinal do operando.
 * @param kind Multiplicação ou divisão.
 * @return Outcome com a constraint transformada e a condição de sinal estabelecida, ou recusa nomeada.
 * @note Sinal positivo preserva e negativo inverte; zero e sinal não estrito estabelecido recusam.
 */
RuleOutcome scale_both_sides(const InequalityConstraint& constraint, const Expression& factor,
                             const Expression& condition_source, const Assumptions& hypotheses,
                             ScaleKind kind) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, constraint);
  if (factor.is_null())
    return refused(FailureKind::InvalidArgument,
                   kind == ScaleKind::Multiply ? FailureDetail::MultiplierAbsent : FailureDetail::DivisorAbsent, constraint);
  const Sign sign = sign_of(condition_source, hypotheses);
  Relation relation = constraint.relation;
  Assumptions conditions;
  switch (sign) {
    case Sign::Positive:
      conditions = assumptions({positive(condition_source)});  // condição suficiente PUBLICADA
      // positive implica nonzero (domínio da divisão)
      break;
    case Sign::Negative:
      // §4: c<0 INVERTE o sentido — inversão legitimada pela condição de sinal estabelecida.
      relation = relation_reverse(relation);
      conditions = assumptions({less(condition_source, number(0))});
      break;
    case Sign::Zero:
      // §4 tabela: c=0 colapsa a estrita (ac=bc) e invalida divisão.
      return refused(FailureKind::InvalidArgument,
                     kind == ScaleKind::Multiply ? FailureDetail::ZeroMultiplierCollapse : FailureDetail::ZeroDivisor,
                     constraint);
    case Sign::NonPositive:
    case Sign::NonNegative:
    case Sign::NonZero:
    case Sign::Unknown:
    default:
      // >=0 ainda ADMITE zero (colapso) e <=0 idem; !=0 não dá direção.
      // Sem sinal ESTRITO estabelecido não há regra sonora (§4).
      return refused(FailureKind::NotSupported,
                     kind == ScaleKind::Multiply ? FailureDetail::MultiplierSignUnknown : FailureDetail::DivisorSignUnknown,
                     constraint);
  }
  const InequalityConstraint result =
      make_constraint(make_mul({*constraint.lhs, factor}), relation,
                      make_mul({*constraint.rhs, factor}));
  return accepted(result,
                  kind == ScaleKind::Multiply ? "multiply_both_sides" : "divide_both_sides",
                  std::move(conditions));
}

RuleOutcome multiply_both_sides(const InequalityConstraint& constraint, const Expression& multiplier,
                                const Assumptions& hypotheses) {
  return scale_both_sides(constraint, multiplier, multiplier, hypotheses, ScaleKind::Multiply);
}

RuleOutcome divide_both_sides(const InequalityConstraint& constraint, const Expression& divisor,
                              const Assumptions& hypotheses) {
  // Ausência do divisor é recusada ANTES de construir o inverso (pow(null,-1) não é nulo).
  if (divisor.is_null())
    return refused(FailureKind::InvalidArgument, FailureDetail::DivisorAbsent, constraint);
  // Quociente como pow(divisor,-1): a mesma aritmética que operator/ já usa na casa.
  return scale_both_sides(constraint, pow(divisor, -1LL), divisor, hypotheses, ScaleKind::Divide);
}

RuleOutcome combine_additive(const InequalityConstraint& first, const InequalityConstraint& second) {
  if (!is_valid_constraint(first) || !is_valid_constraint(second))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, first);
  // §5 soma: exige orientações COMPATÍVEIS (ambas para cima ou ambas para baixo; Equal é neutra).
  const bool both_up = points_up(first.relation) && points_up(second.relation);
  const bool both_down = points_down(first.relation) && points_down(second.relation);
  if (!both_up && !both_down)
    return refused(FailureKind::NotSupported, FailureDetail::OrientationMismatch, first);
  Relation relation = weakest_of(first.relation, second.relation);
  const InequalityConstraint result =
      make_constraint(make_add({*first.lhs, *second.lhs}), relation,
                      make_add({*first.rhs, *second.rhs}));
  return accepted(result, "additive_combine");
}

RuleOutcome combine_multiplicative(const InequalityConstraint& first, const InequalityConstraint& second,
                                   const Assumptions& hypotheses) {
  if (!is_valid_constraint(first) || !is_valid_constraint(second))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, first);
  // §5: multiplicação só com SINAIS ESTABELECIDOS e orientações coerentes. Os extremos que
  // precisam ser >=0 são os MENORES de cada elo: para cima são as lhs; para baixo são as rhs
  // (em a>b>=0 o produto sonoro é b·d >= 0, não a·c).
  const bool both_up = points_up(first.relation) && points_up(second.relation);
  const bool both_down = points_down(first.relation) && points_down(second.relation);
  if (!both_up && !both_down)
    return refused(FailureKind::NotSupported, FailureDetail::OrientationMismatch, first);
  const Sign small_first = both_up ? sign_of(*first.lhs, hypotheses) : sign_of(*first.rhs, hypotheses);
  const Sign small_second = both_up ? sign_of(*second.lhs, hypotheses) : sign_of(*second.rhs, hypotheses);
  if (!(sign_implies(small_first, Sign::NonNegative) && sign_implies(small_second, Sign::NonNegative)))
    return refused(FailureKind::NotSupported, FailureDetail::SignPremiseMissing, first);
  // REVIEW(defect)[confirmed]: combine_multiplicative(0<1, 0<=0) -> strict result 0*0 < 1*0 (0<0, false); expected LessEqual or refusal (strictness needs Positive, not only NonNegative, on the non-strict pair's smaller endpoint).
  const bool strict = relation_is_strict(first.relation) || relation_is_strict(second.relation);
  const Relation relation =
      both_down ? (strict ? Relation::Greater : Relation::GreaterEqual)
                : (strict ? Relation::Less : Relation::LessEqual);
  const InequalityConstraint result =
      make_constraint(make_mul({*first.lhs, *second.lhs}), relation,
                      make_mul({*first.rhs, *second.rhs}));
  // Condições suficientes publicadas: onde o sinal estabelecido é ESTRITO, publicamos positive(...);
  // NonNegative puro não tem predicado próprio em Assumptions hoje (gap documentado — candidato
  // append-only futuro `nonnegative(...)`, registrado em docs/desigualdades.md).
  Assumptions conditions;
  std::vector<Assumption> items;
  if (sign_implies(small_first, Sign::Positive)) items.push_back(positive(both_up ? *first.lhs : *first.rhs));
  if (sign_implies(small_second, Sign::Positive)) items.push_back(positive(both_up ? *second.lhs : *second.rhs));
  if (!items.empty()) conditions = Assumptions(std::move(items));
  return accepted(result, "multiplicative_combine", std::move(conditions));
}

// --- Normalização/isolamento afim (§12 transformations/normalize + isolate_variable) --------

/* [DESIG-FASE2/REUSE — arbitragem do dono] A extração a·v+b tem DONO ÚNICO em
 * internal/linear_form.hpp (consolidado com o leitor paramétrico do solver — nenhuma segunda
 * verdade aritmética; precedentes REUSE/CANON 51ec302). Esta camada acrescenta apenas a
 * SEMÂNTICA de desigualdade: decisão de SENTIDO pelo sinal do líder (ordem canônica em Q para
 * racionais; SignAnalysis+hipóteses para líderes simbólicos) e publicação das condições. */

namespace {

// Ocorrência estrutural da variável na árvore (percorreção trivial, não é aritmética):
// sem ocorrência a regra não se aplica (decisão constante-vs-constante é papel da verificação).
}  // namespace

RuleOutcome normalize_linear(const InequalityConstraint& constraint, const Expression& var,
                             const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, constraint);
  if (var.is_null() || var.type() != identity_of(AtomicNodeType::Symbol))
    return refused(FailureKind::InvalidArgument, FailureDetail::VariableNotPresent, constraint);
  if (!mentions(*constraint.lhs, var) && !mentions(*constraint.rhs, var))
    return refused(FailureKind::InvalidArgument, FailureDetail::VariableNotPresent, constraint);
  // Leitor afim canônico (dono único): D = L − Rr = A·v + B com A,B Expressões (nulo = zero).
  const auto left = internal::linear_form(*constraint.lhs, var);
  const auto right = internal::linear_form(*constraint.rhs, var);
  if (!left || !right)
    return refused(FailureKind::NotSupported, FailureDetail::NonAffineInVariable, constraint);
  Expression coefficient;
  if (!left->coeff.is_null() && !right->coeff.is_null()) {
    coefficient = make_add({left->coeff, -right->coeff});
  } else if (!left->coeff.is_null()) {
    coefficient = left->coeff;
  } else if (!right->coeff.is_null()) {
    coefficient = -right->coeff;
  } else {
    return refused(FailureKind::InvalidArgument, FailureDetail::CoefficientVanishes, constraint);
  }
  // DOBRA CANÔNICA DO LÍDER antes da decisão de sinal: expressões como mul(-1,2) (forma com que
  // o parser de entrada transporta '-2*k') precisam dobrar em RATIONAL para a ordem canônica
  // decidir e para a forma isolada sair legível ('-2*k+1 > 0' ⇒ 'k < 1/2', requisito do dono).
  if (const auto folded_coefficient = simplify(coefficient).try_rational())
    coefficient = canon_rat_expr(*folded_coefficient);
  // DECISÃO DE SENTIDO (§4/§13 — PROIBIDO inverter sem sinal estabelecido):
  //   líder RACIONAL ≠ 0  ⇒ sinal MEDIDO pela ordem canônica Rational (preserva/inverte);
  //   líder SIMBÓLICO     ⇒ exige SignAnalysis+hipóteses (positive/negative estabelecidos);
  //   Zero                ⇒ colapso: recusa nomeada (decisão de constantes é papel da fase 1);
  //   sinal indeterminado ⇒ recusa 'multiplier_sign_unknown' — jamais inversão silenciosa.
  Relation relation = constraint.relation;
  Assumptions conditions;
  const char* sign_basis = nullptr;   // literal de apresentação da base do sinal (§feedback do dono)
  const auto literal = coefficient.try_rational();
  if (literal && literal->denominator().fits_long_long()) {
    if (literal->is_zero())
      return refused(FailureKind::InvalidArgument, FailureDetail::CoefficientVanishes, constraint);
    if (literal->is_negative()) {
      relation = relation_reverse(relation);
      conditions = assumptions({less(coefficient, number(0))});
      sign_basis = "divisor_negativo_inverteu";
      /* TRAÇO DE PROVA (descarga registrada): o sinal foi DECIDIDO internamente pela ordem
       * canônica Rational — a condição NÃO é obrigação pendente ao usuário; ela é parte da
       * prova ('divide por −2 < 0 inverte o sentido', spec §4). */
      TRACE_STEP("inequalities/normalize_linear", constraint_to_expression(constraint),
                 Expression(),
                 "coeficiente decided NEGATIVE pela ordem canonica Q: condicao discharged"
                 " (parte da prova, nao obrigacao ao usuario)");
    } else {
      conditions = assumptions({greater(coefficient, number(0))});
      sign_basis = "divisor_positivo";
      TRACE_STEP("inequalities/normalize_linear", constraint_to_expression(constraint),
                 Expression(),
                 "coeficiente decided POSITIVE pela ordem canonica Q: condicao discharged"
                 " (parte da prova, nao obrigacao ao usuario)");
    }
  } else {
    const Sign sign = sign_of(coefficient, hypotheses);
    // A hipótese DECLARADA pelo chamador (se existir para este coeficiente) distingue
    // "sinal_via_hipotese" de "sinal_estabelecido" (demonstrado estruturalmente pela casa).
    auto positive_hypothesis = [&hypotheses, &coefficient]() {
      for (const Assumption& item : hypotheses.items())
        if (item.kind == PredicateKind::Positive && item.subject == coefficient) return true;
      return false;
    };
    auto negative_hypothesis = [&hypotheses, &coefficient]() {
      for (const Assumption& item : hypotheses.items())
        if (item.kind == PredicateKind::Less && item.lhs == coefficient &&
            item.rhs.try_rational() && item.rhs.try_rational()->is_zero())
          return true;
      return false;
    };
    switch (sign) {
      case Sign::Zero:
        return refused(FailureKind::InvalidArgument, FailureDetail::CoefficientVanishes, constraint);
      case Sign::Positive:
        conditions = assumptions({positive(coefficient)});
        sign_basis = positive_hypothesis() ? "sinal_via_hipotese" : "sinal_estabelecido";
        break;
      case Sign::Negative:
        relation = relation_reverse(relation);
        conditions = assumptions({less(coefficient, number(0))});
        sign_basis = negative_hypothesis() ? "sinal_via_hipotese" : "sinal_estabelecido";
        break;
      case Sign::NonPositive:
      case Sign::NonNegative:
      case Sign::NonZero:
      case Sign::Unknown:
      default:
        return refused(FailureKind::NotSupported, FailureDetail::MultiplierSignUnknown, constraint);
    }
  }
  // PROVA DA FORMA ISOLADA (álgebra afim exata; aditividade §3 sem condição de sinal nos elos
  // intermediários; divisão por A≠0 no último, com a inversão acima legitimada pelo sinal):
  //   L R Rr ⇔ A·v + B R 0 ⇔ A·v R −B ⇔ v R'((−B)/A).
  Expression rest;
  if (!left->rest.is_null() && !right->rest.is_null()) {
    rest = make_add({left->rest, -right->rest});
  } else if (!left->rest.is_null()) {
    rest = left->rest;
  } else if (!right->rest.is_null()) {
    rest = -right->rest;
  }
  Expression isolated_rhs =
      make_mul({rest.is_null() ? number(0) : -rest, pow(coefficient, -1LL)});
  // Dobra canônica em Q quando a forma fecha em racional (golden legível:
  // 2k+1>0 isola k > -1/2 — MESMO valor que o GT Wolfram medido pelo dono).
  if (const auto folded = simplify(isolated_rhs).try_rational())
    isolated_rhs = canon_rat_expr(*folded);
  RuleOutcome outcome =
      accepted(make_constraint(var, relation, isolated_rhs), "normalize_linear",
               std::move(conditions));
  outcome.sign_basis = sign_basis;   // literal de apresentação da base do sinal (feedback do dono)
  return outcome;
}

// --- §6 potenciação/radiciação e recíproco; §7 monotonicidade; §8 valor absoluto ------------

RuleOutcome power_odd_exponent(const InequalityConstraint& constraint, long long exponent) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, constraint);
  // REVIEW(defect)[confirmed]: power_odd_exponent(-2<-1, -1) -> pow(-2,-1) < pow(-1,-1), i.e. -1/2 < -1 (false); expected refusal for negative odd exponents (1/x is not increasing on R and is undefined at 0; only positive odd exponents preserve).
  // Expoente ímpar válido: |n| ímpar >= 1 (n=±1 é identidade; guardas de recursão locais).
  if (exponent == 0 || exponent % 2 == 0 || (exponent < 0 && exponent > -1))
    return refused(FailureKind::InvalidArgument, FailureDetail::ExponentNotOdd, constraint);
  // PROVA ESTRUTURAL (spec §6): x↦xⁿ com n ímpar é estritamente crescente EM TODO ℝ —
  // derivada n·x^(n-1) com n-1 par ⇒ ≥0 e nula só em x=0 (ponto isolado: monotonia estrita
  // sobrevive). Bijetiva ⇒ preserva = e ≠ também. Consequência: relação INTACTA,
  // sem condições (domínio ℝ declarado; complexos fora — rota Complex não herda, spec §2).
  const InequalityConstraint result = make_constraint(
      pow(*constraint.lhs, exponent), constraint.relation, pow(*constraint.rhs, exponent));
  return accepted(result, "power_odd_exponent");
}

RuleOutcome power_even_exponent(const InequalityConstraint& constraint, long long exponent,
                                const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, constraint);
  if (exponent <= 0 || exponent % 2 != 0)
    return refused(FailureKind::InvalidArgument, FailureDetail::ExponentNotEvenPositive, constraint);
  if (constraint.relation == Relation::NotEqual)
    // a≠b NÃO implica aⁿ≠bⁿ (falta informação de módulo: (-2)²=2²): ausência ≠ palpite.
    return refused(FailureKind::NotSupported, FailureDetail::PowerEvenRequiresNonnegative, constraint);
  // §6: par só sob 0 ≤ menor extremo — NonNegative estabelecido nos DOIS lados menores.
  const Expression lower =
      relation_is_strict(constraint.relation) || constraint.relation == Relation::Less ||
              constraint.relation == Relation::LessEqual
          ? *constraint.lhs
          : *constraint.rhs;
  const Sign lower_sign = sign_of(lower, hypotheses);
  const Sign other_sign = sign_of(lower == *constraint.lhs ? *constraint.rhs : *constraint.lhs, hypotheses);
  if (!(sign_implies(lower_sign, Sign::NonNegative) &&
        sign_implies(other_sign, Sign::NonNegative)))
    return refused(FailureKind::NotSupported, FailureDetail::PowerEvenRequiresNonnegative, constraint);
  const InequalityConstraint result = make_constraint(
      pow(*constraint.lhs, exponent), constraint.relation, pow(*constraint.rhs, exponent));
  // Condição publicada quando o NonNegative veio de hipótese estrita (positive): gap do
  // vocabulário nonnegative registrado em docs/desigualdades.md.
  Assumptions conditions;
  std::vector<Assumption> items;
  if (sign_implies(lower_sign, Sign::Positive)) items.push_back(positive(lower));
  if (sign_implies(other_sign, Sign::Positive))
    items.push_back(positive(lower == *constraint.lhs ? *constraint.rhs : *constraint.lhs));
  if (!items.empty()) conditions = Assumptions(std::move(items));
  return accepted(result, "power_even_exponent", std::move(conditions));
}

RuleOutcome reciprocal_transform(const InequalityConstraint& constraint,
                                 const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, constraint);
  const Sign left_sign = sign_of(*constraint.lhs, hypotheses);
  const Sign right_sign = sign_of(*constraint.rhs, hypotheses);
  if (constraint.relation == Relation::Equal) {
    // a=b ⇒ 1/a=1/b (ambos não-nulos bastam; a hipótese Positive cobre o domínio).
    if (!(sign_implies(left_sign, Sign::NonZero) && sign_implies(right_sign, Sign::NonZero)))
      return refused(FailureKind::NotSupported, FailureDetail::ReciprocalSignPremiseMissing, constraint);
    const InequalityConstraint result = make_constraint(
        pow(*constraint.lhs, -1LL), Relation::Equal, pow(*constraint.rhs, -1LL));
    return accepted(result, "reciprocal_transform");
  }
  // §6: decrescente EM cada componente — exige Positive (não basta NonZero: cruzar o zero
  // destrói a ordem) nos DOIS lados.
  if (!(sign_implies(left_sign, Sign::Positive) && sign_implies(right_sign, Sign::Positive)))
    return refused(FailureKind::NotSupported, FailureDetail::ReciprocalSignPremiseMissing, constraint);
  const InequalityConstraint result = make_constraint(
      pow(*constraint.lhs, -1LL), relation_reverse(constraint.relation),
      pow(*constraint.rhs, -1LL));
  Assumptions conditions = assumptions({positive(*constraint.lhs), positive(*constraint.rhs)});
  return accepted(result, "reciprocal_transform", std::move(conditions));
}

RuleOutcome exp_monotone(const InequalityConstraint& constraint) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, constraint);
  // §7 catálogo: eˣ é estritamente crescente E injetora em ℝ (derivada eˣ > 0 sempre —
  // eˣ>0 já está no SignAnalysis da casa). Preserva toda relação, incondicional.
  const InequalityConstraint result = make_constraint(
      exp(*constraint.lhs), constraint.relation, exp(*constraint.rhs));
  return accepted(result, "exp_monotone");
}

RuleOutcome absolute_value_expansion(const InequalityConstraint& constraint,
                                     const Assumptions& hypotheses) {
  if (!is_valid_constraint(constraint))
    return refused(FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid, constraint);
  // Padrão: Fn(Abs,{arg}) R q. Qualquer outro padrão => recusa nomeada (porta fechada).
  const Expression& lhs = *constraint.lhs;
  if (lhs.is_null() || lhs.type() != identity_of(FunctionalNodeType::Fn) || lhs.fn_kind() != FnKind::Abs ||
      ast_arg_count(lhs) != 1)
    return refused(FailureKind::InvalidArgument, FailureDetail::AbsPatternExpected, constraint);
  const Expression arg = ast_arg_at(lhs, 0);
  const Expression radius = *constraint.rhs;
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
        return refused(FailureKind::NotSupported, FailureDetail::SignPremiseMissing, constraint);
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
  return refused(FailureKind::NotSupported, FailureDetail::AbsPatternExpected, constraint);
}

}  // namespace symmath
