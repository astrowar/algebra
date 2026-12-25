// diff_detail.hpp — nucleo privado da derivacao REAL (unidade interna do modulo
// calculus-derivative-limit; NAO e API publica).
//
// Regras formais de D[f, x]: soma, produto (n-ario), quociente (via produto com expoente
// negativo), cadeia, potencia de expoente inteiro RACIONAL (d/dx x^(1/2) = 1/2 x^(-1/2)) e
// geral (u^v com v simbolico usa a forma logaritmica), trig diretas/inversas, exp, log.
// Saidas fora do dominio das regras sao ausencia HONESTA (std::nullopt -> Expression() nula
// na camada publica), nunca palpite. Toda arvore produzida passa por `tidy`, que remove
// apenas identidades aritmeticas obvias (fatores 1, potencias 0, termos nulos) — sem reordenar.
#pragma once

#include <optional>

#include "symmath/calculus/differentiate.hpp"   // ComponentBlockCause (enum público do canal tipado)
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Derivada formal de `expression` quanto a `variable` sob as hipoteses dadas.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note std::nullopt quando a forma esta fora do dominio das regras implementadas.
 */
std::optional<Expression> diff_core(const Expression& expression, const Expression& variable,
                                    const Assumptions& assumptions);

/**
 * @details [ONDA-1/LIB item1] Classificador PRIVADO do motivo do bloqueio: espelha o dispatch de diff_core em pré-ordem e devolve do ComponentBlockCause do primeiro nó que BLOQUEIA a derivação sob as hipóteses dadas (vazias nas portas multivariadas).
 * @return ComponentBlockCause produzido pela operação.
 * @note Puramente diagnóstico: nunca decide valor; Unknown quando nada estruturalmente atribuível foi encontrado (o canal kind-only segue como está — OAD-103).
 */
ComponentBlockCause classify_component_block(const Expression& expression,
                                             const Expression& variable);

}  // namespace symmath