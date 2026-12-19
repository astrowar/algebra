// proof_origin_name — ponto ÚNICO dos literais canônicos de ProofOrigin [SPRINT-2/F1].
// Espelho do padrão integration_status_name(): switch exhaustivo + borda "?" para valores
// fora do enum (append-only: um valor novo só existe depois de adicionado ao enum).
#include "symmath/core/proof_origin.hpp"

namespace symmath {

const char* proof_origin_name(ProofOrigin origin) {
  switch (origin) {
    case ProofOrigin::Unverified: return "unverified";
    case ProofOrigin::ExactComputation: return "exact_computation";
    case ProofOrigin::VerificationBySubstitution: return "verification_by_substitution";
    case ProofOrigin::RewritingProved: return "rewriting_proved";
    case ProofOrigin::ExhaustiveEnumeration: return "exhaustive_enumeration";
    case ProofOrigin::StructuralInduction: return "structural_induction";
    case ProofOrigin::UserAssumed: return "user_assumed";
  }
  return "?";
}

}  // namespace symmath