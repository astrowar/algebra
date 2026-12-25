// EDOs — face AVANÇADA: corpos de AUSÊNCIA NOMEADA. Ver include/symmath/numeric/ode_advanced.hpp.
//
// Este arquivo não integra nada: ele DECLARA capacidade e recusa com canal. As quatro funções seguem
// o mesmo esquema em dois tempos, porque a ordem é contrato:
//   1) validação estrutural da entrada -> InvalidArgument com motivo próprio (entrada fora do domínio);
//   2) capacidade -> NotSupported com o literal devolvido por `ode_advanced_absence_reason` (ausência).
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

const char* ode_advanced_face_name(OdeAdvancedFace face) {
  switch (face) {
    case OdeAdvancedFace::Events: return "events";
    case OdeAdvancedFace::BoundaryValue: return "boundary-value";
    case OdeAdvancedFace::StiffnessDiagnosis: return "stiffness-diagnosis";
    case OdeAdvancedFace::AutomaticJacobian: return "automatic-jacobian";
  }
  return "unknown-face";   // enum fora de faixa: diagnostico honesto, nunca UB por string nula
}

const char* ode_advanced_absence_reason(OdeAdvancedFace face) {
  switch (face) {
    // Eventos: falta o gancho de root-finding entre nós aceitos pelo integrador (EDO-002b).
    case OdeAdvancedFace::Events: return "no_event_detection_hook";
    // Contorno: o laço externo (shooting/diferenças finitas/colocação) não tem corpo (SOLV-F4b).
    case OdeAdvancedFace::BoundaryValue: return "bvp_backend_not_implemented";
    // Rigidez: medir exige espectro/jacobiana, capacity HOLD-declarada (EDO-005 + ROAD-012).
    case OdeAdvancedFace::StiffnessDiagnosis: return "stiffness_measure_not_implemented";
    // Jacobiana: falta a conversão custom_function("y_j",{x}) -> símbolo livre testada (ROAD-012).
    case OdeAdvancedFace::AutomaticJacobian: return "state_back_substitution_not_implemented";
  }
  return "unknown_face";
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

namespace {

/**
 * @details Verifica se o sistema de EDO está declarado com equações, unknowns e variável.
 * @return true quando os três elementos estruturais estão presentes.
 */
bool system_is_declared(const OdeSystem& system) {
  return !system.equations.empty() && !system.unknowns.empty() && !system.variable.is_null();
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
 * @details Devolve o motivo de ausência quando o sistema não está declarado.
 * @return Literal de ausência, ou std::nullopt quando o sistema está declarado.
 */
std::optional<const char*> system_absence_reason(const OdeSystem& system) {
  if (system.equations.empty() || system.unknowns.empty()) return "system_without_unknowns";
  if (system.variable.is_null()) return "system_without_variable";
  return std::nullopt;
}

}  // namespace

OdeEventsOutcome locate_ode_events(const OdeSystem& system, const OdeRange& range,
                                  const std::vector<OdeEvent>& events) {
  OdeEventsOutcome outcome;   // default = ausência explícita (NotConverged + NotSupported)
  if (events.empty()) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "empty_event_list";
    return outcome;
  }
  for (const OdeEvent& event : events) {
    if (event.condition.is_null()) {
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = "null_condition";
      return outcome;
    }
    if (event.direction < -1 || event.direction > 1) {
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = "direction_out_of_range";
      return outcome;
    }
  }
  const auto missing = system_absence_reason(system);
  if (missing) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = *missing;
    return outcome;
  }
  if (!has_rational_bounds(range)) {
    // O intervalo também é ENTRADA: malformado, recusa antes de qualquer capacidade.
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "non_rational_interval_bounds";
    return outcome;
  }
  // Entrada bem-formada: capacidade ausente, nomeada. Nenhum cruzamento é publicado — vazio aqui
  // significa "nada medido", jamais "nenhuma travessia existe".
  outcome.failure = FailureKind::NotSupported;
  outcome.reason = ode_advanced_absence_reason(OdeAdvancedFace::Events);
  return outcome;
}

ShootingOutcome bvp_shooting(const BvpProblem& problem, const OdeOptions& options) {
  ShootingOutcome outcome;   // integrated=false, residual ausente, status de ausência
  (void)options;   // OdeOptions existe como superfície estável da família; sem backend, nada consome
  const bool declared = system_is_declared(problem.system);
  if (!declared) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = system_absence_reason(problem.system).value_or(nullptr);
    return outcome;
  }
  if (problem.conditions.empty()) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "missing_boundary_conditions";
    return outcome;
  }
  for (const BvpCondition& condition : problem.conditions) {
    if (condition.component >= problem.system.unknowns.size()) {
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = "component_out_of_range";
      return outcome;
    }
    if (condition.at_start.is_null() || condition.at_end.is_null()) {
      outcome.failure = FailureKind::InvalidArgument;
      outcome.reason = "null_boundary_value";
      return outcome;
    }
  }
  if (!has_rational_bounds(problem.interval)) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "non_rational_interval_bounds";
    return outcome;
  }
  // Well-formed mas sem corpo: shooting precisa de laço externo sobre a trajetória (card SOLV-F4b).
  outcome.failure = FailureKind::NotSupported;
  outcome.reason = ode_advanced_absence_reason(OdeAdvancedFace::BoundaryValue);
  return outcome;
}

StiffnessDiagnosis stiffness_diagnosis(const OdeSystem& system, const OdeRange& range) {
  StiffnessDiagnosis diagnosis;   // stiff_declared=false, sampled_nodes=0, opcionais vazios
  const auto missing = system_absence_reason(system);
  if (missing) {
    diagnosis.failure = FailureKind::InvalidArgument;
    diagnosis.reason = *missing;
    return diagnosis;
  }
  if (!has_rational_bounds(range)) {
    diagnosis.failure = FailureKind::InvalidArgument;
    diagnosis.reason = "non_rational_interval_bounds";
    return diagnosis;
  }
  // Sem corpo: rigidez SEM medição não se declara. Nenhum opcional é preenchido — opcionais vazios
  // são a afirmação de que nada foi medido, o contrário de zeros plausíveis.
  diagnosis.failure = FailureKind::NotSupported;
  diagnosis.reason = ode_advanced_absence_reason(OdeAdvancedFace::StiffnessDiagnosis);
  return diagnosis;
}

JacobianOutcome ode_jacobian(const OdeSystem& system) {
  JacobianOutcome outcome;   // rows vazio, components 0, failure de ausência
  outcome.components = system.unknowns.size();
  const auto missing = system_absence_reason(system);
  if (missing) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = *missing;
    return outcome;
  }
  // Sem corpo: ∂g_i/∂y_j exige a conversão internal-state -> símbolo livre ainda sem face pública.
  outcome.failure = FailureKind::NotSupported;
  outcome.reason = ode_advanced_absence_reason(OdeAdvancedFace::AutomaticJacobian);
  return outcome;
}

}  // namespace symmath