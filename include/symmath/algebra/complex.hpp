// Expansão de expressões complexas com aritmética fechada em Q(i) (D28/D29):
// tudo exato, sem aproximação; confiança no par informado por construção (não há
// prova pública de realidade — a ordenação recusa complexos).
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"   // FrontierReport (canais *_report aditivos)

namespace symmath {

/// Expande a expressão tratando os componentes como complexos exatos em Q(i)
/// (re/uniformiza somas e produtos sobre partes real/imaginária).
/// Ausência honesta: formas fora do alcance reconhecido permanecem intactas.
/// Ex.: `complex_expand(complex_number(number(1), number(2)) + number(3))` combina as partes reais.
SYMMATH_API Expression complex_expand(const Expression& expression);
/// Variante sob hipóteses: aceita o parâmetro por compatibilidade de assinatura, mas hoje
/// NÃO altera o resultado — o fechamento só toca operandos LITERAIS em Q(i), independentes
/// das variáveis hipotecadas (ver src/algebra/complex.cpp).
SYMMATH_API Expression complex_expand(const Expression& expression, const Assumptions& assumptions);

// --- Operacoes pontuais sobre Complex (aditivo; docs/TODO.md §CPL §4) -----------------
//
// Conjugado z̄: inverte o sinal da parte imaginária quando z é literal em Q(i) (inclui a
// constante i), e distribui sobre soma/produto/potência inteira de operandos redutíveis
// (old COMPLEX_VALIDATION §7: CM01–CM05). Fora desse alcance devolve std::nullopt
// (verificação: ausência, nunca palpite), nunca Expression() nulo.
SYMMATH_API std::optional<Expression> complex_conjugate(const Expression& value);
// Canal adjunto: entrada nula = InvalidArgument ("null_expression"); face pura nula
// (forma fora do alcance) = NotSupported, reason nullptr. Sucesso: failure None.
SYMMATH_API FrontierReport complex_conjugate_report(const Expression& value);

// Modulo |z| = sqrt(re² + im²): RACIONAL EXATO quando re²+im² é quadrado perfeito
// (|3+4i| = 5, old CX-14); caso contrário a forma simbólica sqrt(re²+im²) (|1+i| = √2).
// Confia no par informado por construção (D28); std::nullopt fora do alcance reconhecido.
SYMMATH_API std::optional<Expression> complex_abs(const Expression& value);
SYMMATH_API FrontierReport complex_abs_report(const Expression& value);

}  // namespace symmath
