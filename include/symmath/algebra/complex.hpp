// Expansão de expressões complexas com aritmética fechada em Q(i) (D28/D29):
// tudo exato, sem aproximação; confiança no par informado por construção (não há
// prova pública de realidade — a ordenação recusa complexos).
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions_fwd.hpp"  // so declaracoes: const Assumptions&
#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression& (FrontierReport vem de frontier_report.hpp)
#include "symmath/core/frontier_report.hpp"   // FrontierReport (canais *_report aditivos)

namespace symmath {

/**
 * @details Expande a expressão tratando os componentes como complexos exatos em Q(i).
 * @param expression Expressão expandida.
 * @return Forma expandida em Q(i); formas fora do alcance reconhecido permanecem intactas.
 *         Sem hipóteses, sqrt de literal negativo vale no ramo principal (sqrt(-1) -> I)
 *         e regras que exigem sinal/realidade simbólica ficam identidade (conservador).
 */
SYMMATH_API Expression complex_expand(const Expression& expression);
/**
 * @details Expande a expressão como complexo exato em Q(i) sob hipóteses avaliadas.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses declaradas: sqrt(-u) -> I*sqrt(u) quando u >= 0 é provável
 *         (positive/nonnegative/greater); conj/exp(I*a)/sin(x+I*y)/cos(x+I*y) expandem quando
 *         as partes são provavelmente reais. Sinal ou realidade indecidível (ex.: só
 *         real(u) ou nonzero(u) em sqrt(-u)) fica identidade — recusa nomeada
 *         `undecidable_sign`/`undecidable_reality`, nunca palpite.
 * @return Forma expandida em Q(i); formas fora do alcance reconhecido permanecem intactas.
 */
SYMMATH_API Expression complex_expand(const Expression& expression, const Assumptions& assumptions);
/**
 * @details Relata a expansao complexa em Q(i) com canal estruturado de recusa.
 * @param expression Expressao expandida.
 * @return FrontierReport cuja `expression` coincide com `complex_expand(expression)` em
 *         sucesso; InvalidArgument "null_expression" para entrada nula e BudgetExhausted
 *         "budget_exhausted" quando o percurso e truncado por orcamento/profundidade
 *         (COR-02: nunca publica forma parcial). `assumptions_consulted` e false: nao ha
 *         parametro de hipoteses neste overload.
 */
SYMMATH_API FrontierReport complex_expand_report(const Expression& expression);
/**
 * @details Relata a expansao complexa em Q(i) sob hipoteses avaliadas, com canal
 *         estruturado de recusa.
 * @param expression Expressao expandida.
 * @param assumptions Hipoteses declaradas, consultadas pelo percurso (ver
 *         `complex_expand(const Expression&, const Assumptions&)`).
 * @return FrontierReport cuja `expression` coincide com `complex_expand(expression,
 *         assumptions)` em sucesso; InvalidArgument "null_expression" para entrada nula e
 *         BudgetExhausted "budget_exhausted" quando o percurso e truncado por
 *         orcamento/profundidade (COR-02: nunca publica forma parcial).
 *         `assumptions_consulted` e true: as hipoteses foram avaliadas, mesmo que nenhuma
 *         regra guardada disparasse para esta entrada.
 */
SYMMATH_API FrontierReport complex_expand_report(const Expression& expression,
                                                  const Assumptions& assumptions);

/**
 * @details Conjuga um complexo literal em Q(i) invertendo o sinal da parte imaginária.
 * @param value Valor conjugado.
 * @return Conjugado quando a forma é literal ou distribui sobre soma, produto ou potência inteira de operandos redutíveis (ou Conj(x), que involui em x); nullopt fora desse alcance — a representação inerte é o nó Conj via conj().
 */
SYMMATH_API std::optional<Expression> complex_conjugate(const Expression& value);
/**
 * @details Relata o conjugado de um valor com canal estruturado de recusa.
 * @param value Valor conjugado.
 * @return FrontierReport com o conjugado em sucesso; InvalidArgument "null_expression" para entrada nula e NotSupported para forma fora do alcance.
 */
SYMMATH_API FrontierReport complex_conjugate_report(const Expression& value);

/**
 * @details Calcula o módulo de um complexo literal em Q(i).
 * @param value Valor cujo módulo é calculado.
 * @return Raiz exata de re² + im² quando é quadrado perfeito, forma simbólica sqrt(re² + im²) caso contrário; nullopt fora do alcance reconhecido.
 */
SYMMATH_API std::optional<Expression> complex_abs(const Expression& value);
/**
 * @details Relata o módulo de um complexo literal em Q(i) com canal estruturado de recusa.
 * @return FrontierReport com o módulo exato em sucesso e o motivo nomeado da recusa quando fora do alcance reconhecido.
 */
SYMMATH_API FrontierReport complex_abs_report(const Expression& value);

}  // namespace symmath
