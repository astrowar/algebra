// EDOs — face AVANÇADA: corpos de AUSÊNCIA NOMEADA. Ver include/symmath/numeric/ode_advanced.hpp.
//
// Este arquivo não integra nada: ele DECLARA capacidade e recusa com canal. As quatro funções seguem
// o mesmo esquema em dois tempos, porque a ordem é contrato:
//   1) validação estrutural da entrada -> InvalidArgument com motivo próprio (entrada fora do domínio);
//   2) capacidade -> NotProven com o literal devolvido por `ode_advanced_absence_reason` (ausência).
// Cada recusa carrega também o `OdeAdvancedRefusal` tipado (E-02) via `set_refusal`; `reason`
// é apenas o diagnóstico derivado de `ode_advanced_refusal_name`.
// Nenhuma linha aqui fabrica valor numérico, coeficiente ou cruzamento. A razão é a regra da casa
// (docs/mission_rules.md): ausência honesta nunca palpite; recusa sem nome é diagnósticos perdido.
//
// Por que as faces não delegam para src/numeric/ode.cpp: aquele TU mantém o machinery do IVP e suas
// ajudantes (`coupled_shape`, `read_initial`, parse de condição) são INTERNAS ao arquivo. Copiá-las
// para cá duplicaria convenção pública sem medição — exatamente o oposto do append-only DEC-35 sob a
// prioridade-TAMANHO do dono. Quando um card landar, o corpo nasce NO machinery existente e este TU
// passa a encaminhar; até lá, encaminharia para... uma ausência, com mais código.
#include "symmath/numeric/ode_advanced.hpp"

namespace symmath {

OdeAdvancedRefusal ode_advanced_absence_reason(OdeAdvancedFace face) {
  switch (face) {
    // Eventos: falta o gancho de root-finding entre nós aceitos pelo integrador (EDO-002b).
    case OdeAdvancedFace::Events: return OdeAdvancedRefusal::EventDetectionNotImplemented;
    // Contorno: o laço externo (shooting/diferenças finitas/colocação) não tem corpo (SOLV-F4b).
    case OdeAdvancedFace::BoundaryValue: return OdeAdvancedRefusal::BvpBackendNotImplemented;
    // Rigidez: medir exige espectro/jacobiana, capacity HOLD-declarada (EDO-005 + ROAD-012).
    case OdeAdvancedFace::StiffnessDiagnosis:
      return OdeAdvancedRefusal::StiffnessMeasureNotImplemented;
    // Jacobiana: falta a conversão custom_function("y_j",{x}) -> símbolo livre testada (ROAD-012).
    case OdeAdvancedFace::AutomaticJacobian: return OdeAdvancedRefusal::JacobianNotImplemented;
  }
  return OdeAdvancedRefusal::BvpBackendNotImplemented;
}

bool ode_advanced_available(OdeAdvancedFace face) {
  // Verdadeira hoje só quando um corpo foi medido e landed. As quatro frentes estão declaradas e
  // bloqueadas por card (docs/BLOCKING.md §C: EDO-002b, EDO-005; docs/TODO_old.md: SOLV-F4b, ROAD-012),
  // logo a resposta honesta é FALSE para todas — e esse FALSE é pinado por teste para que ninguém
  // publique capacidade sem flip deliberado do pino.
  switch (face) {
    case OdeAdvancedFace::Events:
    case OdeAdvancedFace::BoundaryValue:
    case OdeAdvancedFace::StiffnessDiagnosis:
    case OdeAdvancedFace::AutomaticJacobian:
      return false;
  }
  return false;
}

const char* ode_advanced_refusal_name(OdeAdvancedRefusal refusal) {
  switch (refusal) {
    case OdeAdvancedRefusal::SystemWithoutUnknowns: return "system_without_unknowns";
    case OdeAdvancedRefusal::SystemWithoutVariable: return "system_without_variable";
    case OdeAdvancedRefusal::EmptyEventList: return "empty_event_list";
    case OdeAdvancedRefusal::NullCondition: return "null_condition";
    case OdeAdvancedRefusal::DirectionOutOfRange: return "direction_out_of_range";
    case OdeAdvancedRefusal::NonRationalIntervalBounds: return "non_rational_interval_bounds";
    case OdeAdvancedRefusal::MissingBoundaryConditions: return "missing_boundary_conditions";
    case OdeAdvancedRefusal::ComponentOutOfRange: return "component_out_of_range";
    case OdeAdvancedRefusal::NullBoundaryValue: return "null_boundary_value";
    case OdeAdvancedRefusal::EventDetectionNotImplemented: return "no_event_detection_hook";
    case OdeAdvancedRefusal::BvpBackendNotImplemented: return "bvp_backend_not_implemented";
    case OdeAdvancedRefusal::StiffnessMeasureNotImplemented:
      return "stiffness_measure_not_implemented";
    case OdeAdvancedRefusal::JacobianNotImplemented: return "state_back_substitution_not_implemented";
  }
  return "?";   // enum fora de faixa: diagnóstico honesto, nunca UB por string nula
}

FailureKind ode_advanced_refusal_failure_kind(OdeAdvancedRefusal refusal) {
  switch (refusal) {
    case OdeAdvancedRefusal::EventDetectionNotImplemented:
    case OdeAdvancedRefusal::BvpBackendNotImplemented:
    case OdeAdvancedRefusal::StiffnessMeasureNotImplemented:
    case OdeAdvancedRefusal::JacobianNotImplemented:
      return FailureKind::NotProven;  // capacidade ausente (E-05)
    case OdeAdvancedRefusal::SystemWithoutUnknowns:
    case OdeAdvancedRefusal::SystemWithoutVariable:
    case OdeAdvancedRefusal::EmptyEventList:
    case OdeAdvancedRefusal::NullCondition:
    case OdeAdvancedRefusal::DirectionOutOfRange:
    case OdeAdvancedRefusal::NonRationalIntervalBounds:
    case OdeAdvancedRefusal::MissingBoundaryConditions:
    case OdeAdvancedRefusal::ComponentOutOfRange:
    case OdeAdvancedRefusal::NullBoundaryValue:
      return FailureKind::InvalidArgument;  // defeitos de entrada
    default:
      return FailureKind::InvalidArgument;  // valor fora de faixa
  }
}

namespace {

/**
 * @details Publica uma recusa tipada num outcome: `failure` vem da tabela única de
 * `ode_advanced_refusal_failure_kind`, `reason` é o diagnóstico derivado e `refusal` carrega
 * o valor tipado. Os quatro outcomes compartilham os três campos (mesma forma).
 */
// Motivo de ausência como enum: a conversao para texto e da UI.
FailureDetail ode_advanced_refusal_detail(OdeAdvancedRefusal refusal) {
  switch (refusal) {
    case OdeAdvancedRefusal::EventDetectionNotImplemented:
      return FailureDetail::NoEventDetectionHook;
    case OdeAdvancedRefusal::BvpBackendNotImplemented:
      return FailureDetail::BvpBackendNotImplemented;
    case OdeAdvancedRefusal::StiffnessMeasureNotImplemented:
      return FailureDetail::StiffnessMeasureNotImplemented;
    case OdeAdvancedRefusal::JacobianNotImplemented:
      return FailureDetail::StateBackSubstitutionNotImplemented;
    case OdeAdvancedRefusal::EmptyEventList: return FailureDetail::EmptyEventList;
    case OdeAdvancedRefusal::NullCondition: return FailureDetail::NullCondition;
    case OdeAdvancedRefusal::DirectionOutOfRange: return FailureDetail::DirectionOutOfRange;
    case OdeAdvancedRefusal::NonRationalIntervalBounds:
      return FailureDetail::NonRationalIntervalBounds;
    case OdeAdvancedRefusal::MissingBoundaryConditions:
      return FailureDetail::MissingBoundaryConditions;
    case OdeAdvancedRefusal::ComponentOutOfRange: return FailureDetail::ComponentOutOfRange;
    case OdeAdvancedRefusal::NullBoundaryValue: return FailureDetail::NullBoundaryValue;
    case OdeAdvancedRefusal::SystemWithoutUnknowns: return FailureDetail::SystemWithoutUnknowns;
    case OdeAdvancedRefusal::SystemWithoutVariable: return FailureDetail::SystemWithoutVariable;
    default: return FailureDetail::None;
  }
}

template <typename Outcome>
void set_refusal(Outcome& outcome, OdeAdvancedRefusal refusal) {
  outcome.failure = ode_advanced_refusal_failure_kind(refusal);
  outcome.refusal = refusal;
  outcome.reason = ode_advanced_refusal_detail(refusal);
}

/**
 * @details Verifica se ambas as bordas do intervalo são racionais.
 * @return true quando lower e upper dobram em Rational.
 */
bool has_rational_bounds(const OdeRange& range) {
  const auto lower = range.lower.try_rational();
  const auto upper = range.upper.try_rational();
  return lower.has_value() && upper.has_value();
}

/**
 * @details Devolve a recusa tipada quando o sistema não está declarado.
 * @return OdeAdvancedRefusal, ou std::nullopt quando o sistema está declarado.
 */
std::optional<OdeAdvancedRefusal> system_absence_reason(const OdeSystem& system) {
  if (system.equations.empty() || system.unknowns.empty())
    return OdeAdvancedRefusal::SystemWithoutUnknowns;
  if (system.variable.is_null()) return OdeAdvancedRefusal::SystemWithoutVariable;
  return std::nullopt;
}

}  // namespace

OdeEventsOutcome locate_ode_events(const OdeSystem& system, const OdeRange& range,
                                  const std::vector<OdeEvent>& events) {
  OdeEventsOutcome outcome;   // default = ausência explícita (NotConverged + NotProven)
  if (events.empty()) {
    set_refusal(outcome, OdeAdvancedRefusal::EmptyEventList);
    return outcome;
  }
  for (const OdeEvent& event : events) {
    if (event.condition.is_null()) {
      set_refusal(outcome, OdeAdvancedRefusal::NullCondition);
      return outcome;
    }
    if (event.direction < -1 || event.direction > 1) {
      set_refusal(outcome, OdeAdvancedRefusal::DirectionOutOfRange);
      return outcome;
    }
  }
  const auto missing = system_absence_reason(system);
  if (missing) {
    set_refusal(outcome, *missing);
    return outcome;
  }
  if (!has_rational_bounds(range)) {
    // O intervalo também é ENTRADA: malformado, recusa antes de qualquer capacidade.
    set_refusal(outcome, OdeAdvancedRefusal::NonRationalIntervalBounds);
    return outcome;
  }
  // Entrada bem-formada: capacidade ausente, nomeada. Nenhum cruzamento é publicado — vazio aqui
  // significa "nada medido", jamais "nenhuma travessia existe".
  set_refusal(outcome, OdeAdvancedRefusal::EventDetectionNotImplemented);
  return outcome;
}

ShootingOutcome bvp_shooting(const BvpProblem& problem, const OdeOptions& options) {
  ShootingOutcome outcome;   // integrated=false, residual ausente, status de ausência
  (void)options;   // OdeOptions existe como superfície estável da família; sem backend, nada consome
  const auto missing = system_absence_reason(problem.system);
  if (missing) {
    set_refusal(outcome, *missing);
    return outcome;
  }
  if (problem.conditions.empty()) {
    set_refusal(outcome, OdeAdvancedRefusal::MissingBoundaryConditions);
    return outcome;
  }
  for (const BvpCondition& condition : problem.conditions) {
    if (condition.component >= problem.system.unknowns.size()) {
      set_refusal(outcome, OdeAdvancedRefusal::ComponentOutOfRange);
      return outcome;
    }
    if (condition.at_start.is_null() || condition.at_end.is_null()) {
      set_refusal(outcome, OdeAdvancedRefusal::NullBoundaryValue);
      return outcome;
    }
  }
  if (!has_rational_bounds(problem.interval)) {
    set_refusal(outcome, OdeAdvancedRefusal::NonRationalIntervalBounds);
    return outcome;
  }
  // Well-formed mas sem corpo: shooting precisa de laço externo sobre a trajetória (card SOLV-F4b).
  set_refusal(outcome, OdeAdvancedRefusal::BvpBackendNotImplemented);
  return outcome;
}

StiffnessDiagnosis stiffness_diagnosis(const OdeSystem& system, const OdeRange& range) {
  StiffnessDiagnosis diagnosis;   // stiff_declared=false, sampled_nodes=0, opcionais vazios
  const auto missing = system_absence_reason(system);
  if (missing) {
    set_refusal(diagnosis, *missing);
    return diagnosis;
  }
  if (!has_rational_bounds(range)) {
    set_refusal(diagnosis, OdeAdvancedRefusal::NonRationalIntervalBounds);
    return diagnosis;
  }
  // Sem corpo: rigidez SEM medição não se declara. Nenhum opcional é preenchido — opcionais vazios
  // são a afirmação de que nada foi medido, o contrário de zeros plausíveis.
  set_refusal(diagnosis, OdeAdvancedRefusal::StiffnessMeasureNotImplemented);
  return diagnosis;
}

JacobianOutcome ode_jacobian(const OdeSystem& system) {
  JacobianOutcome outcome;   // rows vazio, components 0, failure de ausência
  outcome.components = system.unknowns.size();
  const auto missing = system_absence_reason(system);
  if (missing) {
    set_refusal(outcome, *missing);
    return outcome;
  }
  // Sem corpo: ∂g_i/∂y_j exige a conversão internal-state -> símbolo livre ainda sem face pública.
  set_refusal(outcome, OdeAdvancedRefusal::JacobianNotImplemented);
  return outcome;
}

}  // namespace symmath