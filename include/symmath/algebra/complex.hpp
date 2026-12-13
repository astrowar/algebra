// Expandir expressoes complexas, assumindo variaveis reais quando solicitado.
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

SYMMATH_API Expression complex_expand(const Expression& expression);
SYMMATH_API Expression complex_expand(const Expression& expression, const Assumptions& assumptions);

// --- Operacoes pontuais sobre Complex (aditivo; docs/complex_analysis.md §4) -----------------
//
// Conjugado z̄: inverte o sinal da parte imaginária quando z é literal em Q(i) (inclui a
// constante i), e distribui sobre soma/produto/potência inteira de operandos redutíveis
// (old COMPLEX_VALIDATION §7: CM01–CM05). Fora desse alcance devolve AUSÊNCIA (Expression()),
// nunca palpite: sem representação de conj inerte na AST, devolver z seria mentira.
SYMMATH_API Expression complex_conjugate(const Expression& value);

// Modulo |z| = sqrt(re² + im²): RACIONAL EXATO quando re²+im² é quadrado perfeito
// (|3+4i| = 5, old CX-14); caso contrário a forma simbólica sqrt(re²+im²) (|1+i| = √2).
// Confia no par informado por construção (D28); ausência fora do alcance reconhecido.
SYMMATH_API Expression complex_abs(const Expression& value);

}  // namespace symmath
