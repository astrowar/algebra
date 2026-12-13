// Derivacao — ESQUELETO (superficie de D e de Derivative no Wolfram).
//
// duas visoes distintas, ambas necessarias:
//   * derivada como EXPRESSAO      differentiate(f, x)            → D[f, x]
//   * derivada como OPERADOR       derivative_of(f, {n})          → Derivative[n][f]
//
// Decisões registradas:
//   * a variavel é `Expression`, não `Identifier`: as páginas mostram derivação quanto a
//     f(x) e a índices (x₁), e a comparação é estrutural;
//   * ordem também é `Expression`, porque a página aceita ordem simbólica n (inteira positiva);
//   * ordem negativa é ENTRADA INVÁLIDA e lança std::domain_error — devolver a entrada seria
//     exatamente o silêncio que a política de falhas proíbe; ordem zero é identidade legítima;
//   * regras do usuário viram RewriteTable PASSADA COMO VALOR (não own-values globais);
//   * ordem negativa não significa integral: sobrecarga rejeitada, `integrate` tem API própria;
//   * derivada em um ponto é apenas `substitute` do resultado, sem rotina nova.
#pragma once
#include "symmath/core/api.hpp"

#include <initializer_list>
#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/engine/composition.hpp"    // ExprFunction
#include "symmath/engine/definitions.hpp"    // RewriteTable (regras do usuario)

namespace symmath {

// Uma variável com sua ordem: base das parciais mistas D[f, {{x,2}, {y,1}}].
struct DiffVar {
  Expression variable;
  Expression order;   // padrão 1; aceita expressão inteira simbólica
};

SYMMATH_API inline DiffVar diff_var(const Expression& variable, const Expression& order = Expression()) {
  return DiffVar{variable, order.is_null() ? number(1) : order};
}

// --- derivada como expressão -----------------------------------------------

SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable);
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable,
                         const Assumptions& assumptions);

// Ordem explícita: 0 devolve a entrada (identidade); negativo lança std::domain_error
// (sob SYMMATH_NO_EXCEPTIONS vira trap de plataforma — ver core/trap.hpp).
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable, long long order);

// Parciais mistas: cada DiffVar entra com sua ordem.
SYMMATH_API Expression differentiate(const Expression& expression, std::initializer_list<DiffVar> variables);

// Regras do usuário (ex.: f'[x_] := ...) como valor explícito, sem estado global.
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable,
                         const RewriteTable& user_rules);

// --- derivada como operador --------------------------------------------------

// Derivative[n1, n2, ...][f]; ordens zero em tudo devolvem f (identidade por construcao).
SYMMATH_API Expression derivative_of(const Expression& function_term, const std::vector<long long>& orders);

SYMMATH_API bool is_derivative_operator(const Expression& expression);
SYMMATH_API std::vector<long long> derivative_orders(const Expression& expression);
SYMMATH_API long long total_order(const Expression& operator_expression);
SYMMATH_API ExprFunction operator_form(const Expression& operator_expression);   // analogo de OperatorForm

}  // namespace symmath
