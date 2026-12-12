// Series — ESQUELETO (superficie de Series do tutorial Calculus).
//
// Uma serie truncada nao eh uma expressao comum: carrega variavel, ponto de expansao e
// ordem, e o termo residual O(x)^k faz parte da arvore (FnKind::BigO). Isso evita
// representar truncamento por texto ou por convencao implicita.
#pragma once

#include "symmath/core/expression.hpp"

namespace symmath {

struct SeriesData {
  Expression expression;          // termos conhecidos + residual O(...)^order
  Expression variable;
  long long expansion_point = 0;
  long long order = 0;            // maior expoente retido
};

// Series[f, {x, x0, n}].
SeriesData series(const Expression& expression, const Expression& variable, long long order,
                  long long expansion_point = 0);

// Trunca uma expressao numa ordem dada, acrescentando o residual tipado.
Expression truncate_to_order(const Expression& expression, const Expression& variable,
                             long long order);

// Termo residual O(termo)^ordem, ja como no Fn do nucleo.
Expression big_o(const Expression& term, long long order);

}  // namespace symmath
