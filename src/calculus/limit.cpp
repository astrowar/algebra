// ESQUELETO: limites ainda nao calculam; o contrato ja separa os tres modos.
#include "symmath/calculus/limit.hpp"

namespace symmath {

const char* direction_kind_name(DirectionKind kind) {
  switch (kind) {
    case DirectionKind::TwoSided: return "two-sided";
    case DirectionKind::FromAbove: return "from-above";
    case DirectionKind::FromBelow: return "from-below";
    case DirectionKind::Complex: return "complex";
    case DirectionKind::Angle: return "angle";
  }
  return "?";
}

const char* limit_status_name(LimitStatus status) {
  switch (status) {
    case LimitStatus::Exists: return "exists";
    case LimitStatus::DoesNotExist: return "does-not-exist";
    case LimitStatus::Bounded: return "bounded";
    case LimitStatus::Unknown: return "unknown";
  }
  return "?";
}

LimitResult limit(const Expression&, const LimitPoint&, const Assumptions&, const LimitOptions&) {
  // TODO(Algebra Engine): caminho pretendido e serie/assintotica sobre exp-log (MRV), nao
  // L'Hopital isolado — o que exige `series` disponivel na API. Sem avaliacao exata o caso
  // deve devolver Unknown em vez de um palpite.
  LimitResult result;
  result.failure = FailureKind::NotSupported;   // honestidade de stub
  return result;
}

LimitResult limit_nested(const Expression&, const std::vector<LimitPoint>&, const Assumptions&,
                         const LimitOptions&) {
  // TODO(Algebra Engine): aplicar os pontos na ordem declarada, respeitando que a ordem
  // interna/externa pode mudar o resultado.
  LimitResult result;
  result.failure = FailureKind::NotSupported;   // honestidade de stub
  return result;
}

LimitResult limit_multivariate(const Expression&, const std::vector<LimitPoint>&,
                               const Assumptions&, const LimitOptions&) {
  // TODO(Algebra Engine): existencia simultanea nao decorre dos iterados; caminhos especiais
  // devem ser detectados explicitamente.
  LimitResult result;
  result.failure = FailureKind::NotSupported;   // honestidade de stub
  return result;
}

}  // namespace symmath
