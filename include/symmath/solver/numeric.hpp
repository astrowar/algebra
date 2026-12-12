// Avaliacao numerica de equacoes — FORA DO NUCLEO EXATO.
//
// O SymMath é exato por contrato (`limit` e `integrate` recusam aproximações). Em vez de
// contaminar solve()/integrate(), o caminho numérico fica isolado aqui.
//
// Divergência deliberada em relação à Wolfram: não devolvemos ponto flutuante solto, e sim
// intervalos racionais com cota de erro. Incerteza precisa ser explícita no tipo, não implícita
// na escolha do chamador; e mantém a comparação estrutural funcionando.
#pragma once
#include "symmath/core/api.hpp"

#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

namespace numeric {

// Resultado aproximado com cota de erro: par de racionais que contêm a raiz.
struct BoundedValue {
  Expression midpoint;    // expressão racional representativa
  Expression lower;       // cota inferior
  Expression upper;       // cota superior
  bool converged = false; // false quando o método não estabilizou a cota
};

// NSolve análogo: raízes com intervalo que as contenha.
SYMMATH_API std::vector<BoundedValue> bounded_roots(const std::vector<Expression>& equations,
                                        const std::vector<Expression>& unknowns);

// FindRoot análogo: uma testemunha junto à estimativa inicial.
SYMMATH_API BoundedValue bracketed_root(const Expression& equation, const Expression& unknown,
                            const Expression& initial_estimate);

// Integral numérica (ex-NIntegrate): mantém a fronteira entre exato e aproximado explícita.
SYMMATH_API BoundedValue definite_integral(const Expression& expression, const Expression& variable,
                               const Expression& from, const Expression& to);

}  // namespace numeric

}  // namespace symmath
