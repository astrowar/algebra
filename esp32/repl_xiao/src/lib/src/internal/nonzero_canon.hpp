// nonzero_canon.hpp — forma CANÔNICA do sujeito de uma condição `nonzero(...)` ([CANON-NONZERO]).
//
// REGRA (a mesma já codificada no calculus por 632e9c6, em integ_detail.cpp peel_power_base):
// os zeros/singularidades de b^e com e RACIONAL NÃO-NULO são exatamente os de b. Um canal de
// condições que publica `nonzero(b^e)` descreve a MESMA obrigação numa forma não-canônica;
// `nonzero(b)` é a forma da casa (medido antes: solve(sqrt(a)*x+1==0,x) publicava nonzero(a^(1/2))
// enquanto intg(ln(x^2),x) já publicava nonzero(x)).
//
// POR QUE VIVE AQUI E NÃO EM Assumptions: o tipo não canoniza por si (`with()` é append-only e
// `has_nonzero()` compara estruturalmente — include/symmath/core/assumptions.hpp). Normalizar na
// fábrica reescreveria também o que o CHAMADOR declarou (e os portões avaliativos comparam pela
// forma declarada, ex. integrate.cpp has_nonzero(base)), então a normalização vive no sítio que
// PUBLICA condição inferida. espelho do calculus mantido de propósito: integ_detail.cpp preserva
// seu peel_power_base local (arquivo idêntico à cópia embarcada em esp32/repl_cardputer_slim).
#pragma once

#include "internal/ast_args.hpp"

#include "symmath/algebra/simplify.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace detail {

// Teto de profundidade IDÊNTICO ao espelho do calculus: quatro camadas cobrem todas as formas
// medidas (1/√x chega como pow(pow(x,1/2),-1)); acima do teto devolve o que há — nunca chute.
constexpr int kPeelDepthLimit = 4;

/**
 * @details Lê um expoente como Rational exato, dobrando a aritmética quando necessário.
 * @return Rational exato do expoente, ou std::nullopt quando não é um racional exato.
 */
std::optional<Rational> exact_rational_exponent(const Expression& exponent);

/**
 * @details Reduz um sujeito de condição nonzero à sua forma canônica, descendo potências racionais e somas com zero.
 * @return Sujeito canônico (base da potência ou termo não nulo da soma), intacto quando nenhuma redução se aplica.
 */
Expression peel_nonzero_subject(const Expression& subject);

/**
 * @details Publica uma condição nonzero inferida sobre o sujeito canônico indicado.
 * @return Condição nonzero sobre o sujeito reduzido.
 */
Assumption nonzero_canonical(const Expression& subject);

/**
 * @details Constrói um item de condição Nonzero sem canonicalizar o sujeito.
 * @return Item Nonzero sobre o sujeito exatamente como recebido.
 */
Assumption nonzero_item(const Expression& subject);

}  // namespace detail
}  // namespace symmath
