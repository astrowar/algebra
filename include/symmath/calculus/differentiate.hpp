// Derivacao — ESQUELETO (superficie de D e de Derivative no Wolfram).
//
// duas visoes distintas, ambas necessarias:
//   * derivada como EXPRESSAO      differentiate(f, x)            → D[f, x]
//   * derivada como OPERADOR       derivative_of(f, {n})          → Derivative[n][f]
//
// Decisoes registradas nesta revisao:
//   * derivadas definidas pelo usuario viram RewriteTable PASSADA COMO VALOR, nao estado
//     global (coerente com C1; na Wolfram isso sao own-values implicitos);
//   * ordem negativa NAO significa integral: sobrecarga de significado rejeitada, `integrate`
//     tem API propria;
//   * derivada em um ponto eh apenas substituicao do resultado (substitute), sem rotina nova;
//   * `diff` nao depende da forma canonica de polinomio: regra da cadeia, produto e soma
//     bastam, e a saida pode sair "suja" porque os testes comparam por equivalencia.
#pragma once

#include <initializer_list>
#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/engine/composition.hpp"  // ExprFunction
#include "symmath/engine/definitions.hpp"  // RewriteTable (regras do usuario)

namespace symmath {

// Uma variavel com sua ordem: base das parciais mistas D[f, {{x,2}, {y,1}}].
struct DiffVar {
  Identifier variable;
  long long order = 1;
};

// --- derivada como expressão -------------------------------------------------

Expression differentiate(const Expression& expression, const Identifier& variable);
Expression differentiate(const Expression& expression, const Identifier& variable,
                         long long order);

// Parciais mistas: cada DiffVar entra com sua ordem; todas as ordens zero devolvem f.
Expression differentiate(const Expression& expression, std::initializer_list<DiffVar> variables);

// Regras do usuario (ex.: f'[x_] := ...) como valor explícito, sem estado global.
Expression differentiate(const Expression& expression, const Identifier& variable,
                         const RewriteTable& user_rules);

// --- derivada como operador ---------------------------------------------------

// Derivative[n1, n2, ...][f]; ordens zero em tudo devolvem f (identidade por construcao).
Expression derivative_of(const Expression& function_term, const std::vector<long long>& orders);

bool is_derivative_operator(const Expression& expression);
std::vector<long long> derivative_orders(const Expression& expression);
long long total_order(const Expression& operator_expression);
ExprFunction operator_form(const Expression& operator_expression);   // analogo de OperatorForm

}  // namespace symmath
