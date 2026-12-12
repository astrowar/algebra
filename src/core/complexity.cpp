// ESQUELETO: criterios de complexidade como valores. A contagem ja e real; a
// selecao entre candidatas pertence ao Algebra Engine.
#include "symmath/core/complexity.hpp"

namespace symmath {

ComplexityFunction node_count_cost() {
  return [](const Expression& expression) -> long long {
    return static_cast<long long>(count_nodes(expression));
  };
}

ComplexityFunction leaf_count_cost() {
  // Sem folha/cabecalho distintos neste estagio: equivale a contar nos.
  return node_count_cost();
}

ComplexityFunction with_penalty(ComplexityFunction base,
                                std::function<long long(const Expression&)> penalty) {
  return [base = std::move(base), penalty = std::move(penalty)](
             const Expression& expression) -> long long {
    const long long total = base(expression) + penalty(expression);
    return total < 0 ? -1 : total;
  };
}

long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression) {
  return cost ? cost(expression) : 0;
}

// TODO(Algebra Engine): usar o criterio para escolher entre candidatas (expandida,
// fatorada, racional comum) respeitando o orcamento de recursos.

}  // namespace symmath
