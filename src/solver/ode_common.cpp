// ode_common.cpp — definições extraídas do header correspondente
// (corpos inline movidos para .cpp; o header guarda só declarações).
#include "solver/ode_common.hpp"
#include <algorithm>
#include <utility>
#include <vector>
#include "internal/ast_args.hpp"
#include "internal/free_symbols.hpp"  // free_symbols_of: binder-aware (dono único)
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/core/identifier_generator.hpp"

namespace symmath {

Expression nth_derivative(const Expression& expression, const Expression& variable,
                                 long long order) {
  Expression current = expression;
  for (long long k = 0; k < order; ++k) current = differentiate(current, variable);
  return current;
}

bool integrable_step(const IntegrationResult& step) {
  return step.resolved() &&
         (step.status == IntegrationStatus::Closed || step.status == IntegrationStatus::Conditional);
}

bool residual_zero_basic(const Expression& candidate) {
  if (candidate.is_null()) return false;
  if (expr_equal(full_simplify(candidate), number(0))) return true;
  return expr_equal(full_simplify(expand(candidate)), number(0));
}

void collect_ids(const Expression& expression, std::vector<Identifier>& out) {
  // Binder-aware (NI-23/24): só símbolos LIVRES contam — parâmetros de Lambda,
  // ligantes de cálculo e a dummy de RootOf não são nomes ocupados.
  for (const Identifier& id : internal::free_symbols_of(expression))
    if (std::find(out.begin(), out.end(), id) == out.end()) out.push_back(id);
}

std::vector<std::pair<Identifier, Expression>> fresh_constants(
    const std::vector<Expression>& scope, unsigned long long count) {
  std::vector<Identifier> taken;
  for (const Expression& item : scope) collect_ids(item, taken);
  IdentifierGenerator generator(Identifier("C", Identifier::Origin::Generated), 1);
  std::vector<std::pair<Identifier, Expression>> constants;
  for (unsigned long long i = 0; i < count; ++i) {
    Identifier candidate = generator.generate();
    while (std::find(taken.begin(), taken.end(), candidate) != taken.end()) {
      generator = generator.advance();
      candidate = generator.generate();
    }
    taken.push_back(candidate);
    constants.emplace_back(candidate, symbol(candidate));
  }
  return constants;
}



}  // namespace symmath
