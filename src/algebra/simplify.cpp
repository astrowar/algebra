// ESQUELETO: Simplify / FullSimplify / Refine devolvem a entrada e as candidatas
// se limitam a propria expressao.
#include "symmath/algebra/simplify.hpp"

namespace symmath {

const char* transformation_scope_name(TransformationScope scope) {
  switch (scope) {
    case TransformationScope::Automatic: return "automatic";
    case TransformationScope::Extended: return "extended";
  }
  return "?";
}

std::vector<ExprFunction> default_transformations(TransformationScope) { return {}; }

Expression simplify(const Expression& expression) { return expression; }

Expression simplify(const Expression& expression, const Assumptions&) { return expression; }

Expression simplify(const Expression& expression, const Assumptions&,
                    const SimplifyOptions&) {
  return expression;
}

Expression full_simplify(const Expression& expression) { return expression; }

Expression full_simplify(const Expression& expression, const Assumptions&) {
  return expression;
}

Expression full_simplify(const Expression& expression, const Assumptions&,
                         const SimplifyOptions&) {
  return expression;
}

std::vector<Expression> candidate_forms(const Expression& expression, const Assumptions&,
                                       const SimplifyOptions&) {
  return {expression};
}

Expression best_candidate(const Expression& expression, const Assumptions&,
                          const SimplifyOptions&) {
  // Sem geracao de formas novas, a melhor candidata eh a propria entrada.
  return expression;
}

Expression refine(const Expression& expression, const Assumptions&) { return expression; }

// TODO(Algebra Engine): gerar candidatas por escopo (Automatic: expand/factor/
// together/cancel; Extended: + identidades de funcoes especiais e trigonometricas),
// avaliar cada uma com SimplifyOptions::cost e respeitar limits/time_budget. A
// selecao deve ser deterministica para manter o contrato funcional.

}  // namespace symmath
