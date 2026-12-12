// Stubs do eixo de raízes: nenhuma raiz é inventada. Ver include/symmath/numeric/roots.hpp.
#include "symmath/numeric/roots.hpp"

namespace symmath {

RootsResult nroots(const Expression&, const Expression&, ClosedFormPolicy, const NumericOptions&) {
  return RootsResult{};
}

RootsResult nroots_system(const std::vector<Expression>&, const std::vector<Expression>&,
                          const NumericOptions&) {
  return RootsResult{};
}

FindRootResult find_root(const std::vector<Expression>&, const std::vector<StartPoint>&,
                         const NumericOptions&) {
  return FindRootResult{};
}

FindRootResult find_root_bracketed(const Expression&, const Expression&, const Rational&,
                                   const Rational&, const NumericOptions&) {
  // Bisseção racional exigiria avaliar f em pontos racionais: hoje evaluate_numeric devolve a entrada,
  // logo não há como produzir cota honesta. Resultado vazio com motivo explícito.
  return FindRootResult{};
}

}  // namespace symmath
