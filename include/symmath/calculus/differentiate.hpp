// Derivacao — ESQUELETO (superficie de D do tutorial Calculus).
//
// Contrato: derivacao simbólica formal, sem avaliacao numerica (para isso existe
// evaluate_numeric, em algebra/structural.hpp). Hipoteses sao passadas separadamente e
// ainda nao alimentam nenhum calculo.
#pragma once

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

// D[f, x] — derivada primeira respecto da variavel.
Expression differentiate(const Expression& expression, const Expression& variable);
Expression differentiate(const Expression& expression, const Expression& variable,
                         const Assumptions& assumptions);

// D[f, {x, n}] — derivada de ordem n. n <= 0 devolve a propria expressao por contrato.
Expression differentiate(const Expression& expression, const Expression& variable, long long order);

}  // namespace symmath
