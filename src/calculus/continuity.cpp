// Continuidade em ponto — implementacao. Ver include/symmath/calculus/continuity.hpp.
#include "symmath/calculus/continuity.hpp"

#include "symmath/algebra/structural.hpp"   // substitute: f(a) nasce da face pública existente
#include "symmath/core/equivalence.hpp"     // igualdade de valores sob prova (canonização real)

namespace symmath {

namespace {

/**
 * @details Indica se o valor é um infinito estendido (+∞ ou −∞), e não nulo, finito ou de outro tipo.
 * @param value valor examinado
 * @return True somente para Extended PosInfinity/NegInfinity.
 */
bool is_infinite_value(const Expression& value) {
  if (value.is_null()) return false;
  if (value.type() != identity_of(NumericNodeType::Extended)) return false;
  const auto kind = extended_kind_of(value);
  return kind == ExtendedKind::PosInfinity || kind == ExtendedKind::NegInfinity;
}

/**
 * @details Coincidência entre dois valores publicados: estrutura primeiro (barato e determinístico), canonização a jusante quando estrutural não fecha (mesma disciplina de equivalent()).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool values_equal(const Expression& left, const Expression& right) {
  if (left.is_null() || right.is_null()) return false;
  if (left == right) return true;
  return equivalent(left, right);
}

}  // namespace

const char* continuity_class_name(ContinuityClass kind) {
  switch (kind) {
    case ContinuityClass::Continuous: return "continuous";
    case ContinuityClass::Removable: return "removable";
    case ContinuityClass::Jump: return "jump";
    case ContinuityClass::Infinite: return "infinite";
    case ContinuityClass::Oscillatory: return "oscillatory";   // reservada: nunca emitida hoje
    case ContinuityClass::Undetermined: return "undetermined";
  }
  return "undetermined";
}

ContinuityClass classify_from_sides(const Expression& from_below_value,
                                    const Expression& from_above_value,
                                    const Expression& value_at_point) {
  // Um lateral sem medição pública ⇒ metade da prova: nada classifica (ausencia != palpite).
  // Vale inclusive contra o polo: +∞ de UM lado só, sem o outro medido, não fecha o veredicto.
  if (from_below_value.is_null() || from_above_value.is_null()) {
    return ContinuityClass::Undetermined;
  }
  // Ambos medidos e algum em ±∞ ⇒ polo (Infinita), qualquer que seja o sinal do outro lado.
  if (is_infinite_value(from_below_value) || is_infinite_value(from_above_value)) {
    return ContinuityClass::Infinite;
  }
  if (!values_equal(from_below_value, from_above_value)) {
    return ContinuityClass::Jump;   // laterais existem e diferem
  }
  // Laterais coincidem: continua ⇔ f(a) existe E coincide; caso contrário é buraco/removível
  // (f(a) ausente ou divergente do limite — redefinível em um ponto).
  if (!value_at_point.is_null() && values_equal(value_at_point, from_below_value)) {
    return ContinuityClass::Continuous;
  }
  return ContinuityClass::Removable;
}

ContinuityReport classify_continuity_at(const Expression& f, const Expression& variable,
                                        const Expression& point) {
  ContinuityReport report;
  if (f.is_null() || variable.is_null() || point.is_null()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "continuity_null_operand";
    return report;
  }
  Direction below_dir;
  below_dir.kind = DirectionKind::FromBelow;
  Direction above_dir;
  above_dir.kind = DirectionKind::FromAbove;
  report.from_below = limit(f, limit_point(variable, point, below_dir));
  report.from_above = limit(f, limit_point(variable, point, above_dir));
  if (report.from_below.failure != FailureKind::None) {
    report.failure = report.from_below.failure;
    return report;
  }
  if (report.from_above.failure != FailureKind::None) {
    report.failure = report.from_above.failure;
    return report;
  }
  // Valor no ponto: substitute + n_evaluate (avaliação local honesta; indeterminados ficam NULOS).
  const Expression substituted = substitute(f, variable, point);
  report.value_at_point = substituted.is_null() ? Expression() : n_evaluate(substituted);
  // Limite comum quando os dois laterais foram medidos com Exists e coincidem.
  if (report.from_below.status == LimitStatus::Exists &&
      report.from_above.status == LimitStatus::Exists &&
      !report.from_below.value.is_null() && !report.from_above.value.is_null() &&
      values_equal(report.from_below.value, report.from_above.value)) {
    report.limit_value = report.from_below.value;
  }
  Expression below_publication = report.from_below.status == LimitStatus::Exists
                                     ? report.from_below.value
                                     : Expression();
  Expression above_publication = report.from_above.status == LimitStatus::Exists
                                     ? report.from_above.value
                                     : Expression();
  report.kind = classify_from_sides(below_publication, above_publication, report.value_at_point);
  return report;
}

}  // namespace symmath