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

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

// Derivada formal de `expression` quanto a `variable` sob as hipoteses dadas.
// std::nullopt quando a forma esta fora do dominio das regras implementadas.
std::optional<Expression> diff_core(const Expression& expression, const Expression& variable,
                                    const Assumptions& assumptions);

}  // namespace symmath