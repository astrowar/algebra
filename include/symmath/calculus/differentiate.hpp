// Derivacao — ESQUELETO (superficie de D e de Derivative do Wolfram).
//
// duas visoes distintas, ambas necessarias:
//   * derivada como EXPRESSAO      differentiate(f, x)              → D[f, x]
//   * derivada como OPERADOR       derivative_term(f, {n})          → Derivative[n][f]
// O operador eh um valor de primeira classe: pode ser guardado, comparado por igualdade
// estrutural e convertido em funcao executavel (operator_form), sem calcular nada.
#pragma once

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/engine/composition.hpp"  // ExprFunction

namespace symmath {

// --- derivada como expressão ----------------------------------------------

// D[f, x] — derivada primeira respecto da variavel.
Expression differentiate(const Expression& expression, const Expression& variable);
Expression differentiate(const Expression& expression, const Expression& variable,
                         const Assumptions& assumptions);

// D[f, {x, n}] — derivada de ordem n; n <= 0 devolve a propria expressao por contrato.
Expression differentiate(const Expression& expression, const Expression& variable, long long order);

// --- derivada como operador -------------------------------------------------

// Derivative[n1, n2, ...][f]: ordens por variavel, na mesma ordem dos argumentos de f.
// Todas as ordens zero devolvem f (Derivative[0][f] == f, por construcao).
Expression derivative_operator(const Expression& function_term,
                               const std::vector<long long>& orders);

bool is_derivative_operator(const Expression& expression);

// Ordens declaradas em um operador; vetor vazio quando o no nao e operador.
std::vector<long long> derivative_orders(const Expression& expression);

// Soma das ordens (ordem total do operador).
long long total_order(const Expression& operator_expression);

// Funcao aplicando uma vez o operador; analogo funcional de OperatorForm.
ExprFunction operator_form(const Expression& operator_expression);

}  // namespace symmath
