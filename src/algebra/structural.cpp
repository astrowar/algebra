// ESQUELETO: operacoes estruturais. Nada e extraido nem substituido ainda.
#include "symmath/algebra/structural.hpp"

namespace symmath {

Expression numerator(const Expression& expression) { return expression; }

Expression denominator(const Expression& expression) { return expression; }

Expression part(const Expression&, const Index&) { return Expression(); }

Expression first(const Expression& expression) { return part(expression, position(1)); }

Expression last(const Expression& expression) {
  return part(expression, from_end(1));
}

Expression part_path(const Expression&, std::initializer_list<Index>) {
  return Expression();
}

long long length(const Expression& e) { return static_cast<long long>(e.args().size()); }

Expression substitute(const Expression& expression,
                      const std::initializer_list<Replacement>&) {
  return expression;
}

Expression substitute(const Expression& expression, const Expression&, const Expression&) {
  return expression;
}

Expression evaluate_numeric(const Expression& expression) { return expression; }

Expression evaluate_numeric(const Expression& expression, const Assumptions&) { return expression; }

// TODO(Numeric): avaliacao com controle de precision.
// TODO(Algebra Engine): extracao real de numerador/denominador e substituicao.

}  // namespace symmath
