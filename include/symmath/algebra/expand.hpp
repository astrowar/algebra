// Expansao algebrica real (Expand / ExpandAll) sobre internal/poly_canon.
// Contratos gerais da familia (ver tambem docs/API.md §2):
//   * puramente funcional (C1): argumentos intactos, mesmo input => mesma saida;
//   * ausencia: formas fora do dominio polinomial sao ATOMOS HONESTOS (permanecem
//     intactos — nao e ausencia); aEXPANSAO em si nunca devolve Expression nulo por
//     "nao sei", apenas identidade ou forma expandida real;
//   * entrada invalida segue a politica de trap (core/trap.hpp).
//
// [B4] CANAL DE RECUSA ESTRUTURADA (`*_report`, norma A1 de core/failure.hpp + tabula normativa
// core/failure_matrix.hpp): adicao pura, NENHUMA assinatura acima muda. Criterio usado nesta
// familia (registrado para nao inflar superficie sem informacao): a expansao NAO TEM sitio de
// recusa invalidante — estouro de orcamento cai em descenso estrutural e formas fora do dominio
// viram atomos honestos (classe-L legitima: "procurei e nada distribuiu" = failure None).
// Por isso `expand_report`/`expand_all_report` nomeiam o UNICO sítio real de recusa (entrada
// nula -> InvalidArgument "null_expression") e, no demais, espelham EXATAMENTE a face pura:
// em sucesso (failure == None) `.expression` é byte-idêntico ao retorno de expand()/expand_all().
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions_fwd.hpp"  // so declaracoes: const Assumptions&
#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression& (FrontierReport vem de frontier_report.hpp)
#include "symmath/core/frontier_report.hpp"

namespace symmath {

/**
 * @details Expande apenas o nível superior de uma expressão.
 * @param expression Expressão expandida.
 * @return Forma expandida do topo; subárvores não canonicalizáveis permanecem como átomos intactos.
 */
SYMMATH_API Expression expand(const Expression& expression);
/**
 * @details Expande apenas o nível superior de uma expressão sob hipóteses.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses que podem habilitar regras de expansão.
 * @return Forma expandida do topo; subárvores não canonicalizáveis permanecem como átomos intactos.
 */
SYMMATH_API Expression expand(const Expression& expression, const Assumptions& assumptions);

/**
 * @details Módulo primo para `expand(expr, Modulus{p})` [C-F22, decisão adotada
 * 2026-12-27]: expansão sobre o kernel polinomial único sobre Q, com redução
 * posterior dos coeficientes módulo `p`. NÃO é domínio GF(p) no `CanonPoly`:
 * a expansão é feita sobre Q e só depois os coeficientes racionais são reduzidos
 * (resíduo em [0, p)); expoentes e átomos não-polimnais permanecem intactos.
 */
struct Modulus {
  long long p = 0;  // característica; validada no cálculo (primo >= 2)
};

/**
 * @details Expande sobre Q e reduz os coeficientes módulo o primo `p` (resíduo
 * em [0, p)); consequência: Frobenius `(x+y)^p = x^p + y^p` módulo `p`.
 * @param expression Expressão expandida.
 * @param modulus Módulo primo.
 * @return Forma expandida com coeficientes reduzidos módulo `p`; entrada inválida
 * (p <= 1, p composto, denominador de coeficiente divisível por p, entrada nula)
 * devolve a entrada inalterada (identidade honesta — a recusa nomeada vive em
 * `expand_report(expr, Modulus)`).
 */
SYMMATH_API Expression expand(const Expression& expression, Modulus modulus);

/**
 * @details Relata a expansão módulo primo com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @param modulus Módulo primo.
 * @return FrontierReport com a forma reduzida em sucesso (failure None); recusas
 * nomeadas InvalidArgument: "modulus_le_one" (p <= 1), "modulus_not_prime" (p
 * composto), "modulus_denominator_not_invertible" (denominador divisível por p),
 * "null_expression" (entrada nula); ResourceLimit "modulus_primality_budget_exceeded"
 * ao estourar o orçamento de trial division. Sob recusa, `.expression` ecoa a entrada.
 */
SYMMATH_API FrontierReport expand_report(const Expression& expression, Modulus modulus);

/**
 * @details Expande recursivamente as subestruturas aritméticas (Add/Mul/Pow) de uma expressão.
 * @param expression Expressão expandida.
 * @return Forma recursivamente expandida; Fn/List/Piecewise/Calculus/Logic são átomos
 * intactos (domínio polinomial — expansão trigonométrica vive em trig_expand e
 * Piecewise em piecewise_expand, faces separadas).
 */
SYMMATH_API Expression expand_all(const Expression& expression);
/**
 * @details Expande recursivamente todas as subestruturas sob hipóteses.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses que podem habilitar regras de expansão.
 * @return Forma recursivamente expandida; formas não canonicalizáveis nas folhas permanecem como átomos intactos.
 */
SYMMATH_API Expression expand_all(const Expression& expression, const Assumptions& assumptions);

/**
 * @details Relata a expansão de nível superior com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @return FrontierReport cuja expressão coincide com expand() em sucesso; entrada nula é a única recusa, InvalidArgument "null_expression".
 */
SYMMATH_API FrontierReport expand_report(const Expression& expression);
/**
 * @details Relata a expansão de nível superior sob hipóteses com canal estruturado de recusa.
 * @return FrontierReport cuja expressão coincide com expand() sob hipóteses em sucesso.
 */
SYMMATH_API FrontierReport expand_report(const Expression& expression, const Assumptions& assumptions);

/**
 * @details Relata a expansão recursiva completa com canal estruturado de recusa.
 * @return FrontierReport cuja expressão coincide com expand_all() em sucesso.
 */
SYMMATH_API FrontierReport expand_all_report(const Expression& expression);
/**
 * @details Relata a expansão recursiva completa sob hipóteses com canal estruturado de recusa.
 * @return FrontierReport cuja expressão coincide com expand_all() sob hipóteses em sucesso.
 */
SYMMATH_API FrontierReport expand_all_report(const Expression& expression,
                                            const Assumptions& assumptions);

/**
 * @details Expande Add, Mul e potências de expoente inteiro não negativo literal sobre os casos de um Piecewise.
 * @param expression Expressão com Piecewise expandida.
 * @return Piecewise com os valores expandidos e as condições preservadas; forma sem Piecewise ou com expoente não inteiro literal permanece fiel.
 */
SYMMATH_API Expression piecewise_expand(const Expression& expression);

/**
 * @details Decompõe logaritmos sob hipóteses de positividade: log(u·v) = log u + log v
 * e log(u^n) = n·log u, usando apenas fatores/bases declaradas positivas (literais
 * racionais positivos são decididos por aritmética). Sem positividade declarada, o
 * logaritmo permanece intacto (ausência honesta — disciplina de `log_decomposition`).
 * @param expression Expressão com logaritmos a decompor.
 * @param assumptions Hipóteses de positividade.
 * @return Forma com os logaritmos decompostos onde as hipóteses autorizam.
 */
SYMMATH_API Expression expand_log(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
