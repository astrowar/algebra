// Avaliacao numerica de equacoes — FORA DO NUCLEO EXATO.
//
// O SymMath e exato por contrato (limit e integrate recusam aproximacoes). Em vez de
// contaminar solve(), o caminho numerico fica isolado aqui e devolve ausencia ate existir
// modulo proprio de aritmetica aproximada. Análogos de NSolve e FindRoot.
#pragma once

#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath {

// NSolve analogo: raizes numericas de um sistema polinomial.
std::vector<Expression> nroots(const std::vector<Expression>& equations,
                               const std::vector<Expression>& unknowns);

// FindRoot analogo: uma testemunha próxima de uma estimativa inicial.
Expression nroot_near(const Expression& equation, const Expression& unknown,
                      const Expression& initial_estimate);

}  // namespace symmath
