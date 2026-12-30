// Transformacoes trigonometricas e de potencias REAIS (lote transcendentes):
// trig_expand/trig_reduce/trig_to_exp alimentados pelo motor interno de identidades
// (tan == sin/cos, reduções angulares, valores especiais); function_expand expande a
// superfície trigonométrica e gamma em argumento racional literal (inteiros positivos
// e meios inteiros positivos; polos e 1/4/3/4 ficam fiéis). Ausência honesta: fora da família coberta as
// funções devolvem a entrada intacta — nunca identidade "quase certa".
//
// [B4] CANAL DE RECUSA ESTRUTURADA: apenas `trig_factor_report` nasce nesta familia, por criterio
// registrado (evita superficie sem informacao): suas ausencias internas JA existem como sitios
// nomeaveis (`trig_factor_form` devolve nullopt em cada um), enquanto trig_expand/trig_reduce/
// trig_to_exp/exp_to_trig/function_expand/power_expand so devolvem IDENTIDADE classe-L legitima —
// para eles uma irma report seria sempre `failure == None`, ou seja, ruido. Onde ha recusa real,
// ha report; onde so ha identidade, a face pura ja diz tudo (norma A1 de core/failure.hpp +
// tabula normativa core/failure_matrix.hpp).
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions_fwd.hpp"  // so declaracoes: const Assumptions&
#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression& (FrontierReport vem de frontier_report.hpp)
#include "symmath/core/frontier_report.hpp"

namespace symmath {

/**
 * @details Reescreve produtos e potências trigonométricas como somas lineares dos mesmos ângulos.
 * @param expression Expressão expandida.
 * @return Forma expandida em somas lineares; tan é reconhecido via sin/cos.
 */
SYMMATH_API Expression trig_expand(const Expression& expression);
/**
 * @details Fatora combinações trigonométricas como polinômio sobre átomos trigonométricos.
 * @param expression Expressão fatorada.
 * @return Forma fatorada; fora da família devolve a entrada intacta.
 */
SYMMATH_API Expression trig_factor(const Expression& expression);
/**
 * @details Relata a fatoração trigonométrica nomeando as frentes de recusa do pipeline.
 * @param expression Expressão fatorada.
 * @return FrontierReport com a forma idêntica a trig_factor() em sucesso; InvalidArgument ou ResourceLimit com motivo nomeado em recusa.
 */
SYMMATH_API FrontierReport trig_factor_report(const Expression& expression);
/**
 * @details Reduz potências e argumentos duplos trigonométricos na direção inversa de trig_expand.
 * @param expression Expressão reduzida.
 * @return Forma reduzida; sem ganho estrito mantém a forma reduzida.
 */
SYMMATH_API Expression trig_reduce(const Expression& expression);

/**
 * @details Converte formas trigonométricas em exponenciais complexas.
 * @param expression Expressão convertida.
 * @return Forma em exponenciais; formas não trigonométricas permanecem intactas.
 */
SYMMATH_API Expression trig_to_exp(const Expression& expression);
/**
 * @details Converte exponenciais de volta para formas trigonométricas: pares de
 * Euler (e^u ± e^(−u))/2 e exponencial única de Euler exp(I·a) → cos(a) + I·sin(a),
 * exp(b + I·a) → exp(b)·(cos(a) + I·sin(a)) e potências de expoente inteiro
 * exp(I·a)^n → cos(n·a) + I·sin(n·a) (só com a unidade imaginária tipada
 * constant("I"); symbol("i") é átomo opaco, DEC-02).
 * @param expression Expressão convertida.
 * @return Forma trigonométrica reconhecida; formas fora do padrão permanecem intactas.
 */
SYMMATH_API Expression exp_to_trig(const Expression& expression);

/**
 * @details Expande a superfície trigonométrica e distribui sobre a forma resultante,
 * e expande gamma em argumento racional literal: gamma(n) = (n-1)! para inteiro
 * positivo n e gamma(k+1/2) = (2k)!/(4^k*k!) * sqrt(pi) para k >= 0 (gamma(1/2) =
 * sqrt(pi), gamma(3/2) = sqrt(pi)/2). Inteiros <= 0 são polos e racionais sem forma
 * radical elementar (1/4, 3/4) permanecem fiéis, assim como argumentos simbólicos.
 * @param expression Expressão expandida.
 * @return Forma expandida via expand() quando há superfície trigonométrica; formas sem
 *         ela saem da passagem de gamma (identidade fora dos padrões cobertos).
 */
SYMMATH_API Expression function_expand(const Expression& expression);

/**
 * @details Expande potências de produtos em potências dos fatores sob hipóteses.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses que habilitam a expansão.
 * @return Forma expandida somente quando as hipóteses cobrem a expansão de potências de produto.
 */
SYMMATH_API Expression power_expand(const Expression& expression, const Assumptions& assumptions);
/**
 * @details Alias fino da variante com hipóteses: não há expansão condicional.
 * @param expression Expressão expandida.
 * @param allow_conditional true delega a power_tree com Assumptions{} (nenhuma hipótese);
 *        false devolve a entrada intacta (identidade). Em ambos os casos as guardas são as
 *        mesmas demonstráveis de power_tree: com true, apenas guardas decididas sem hipóteses
 *        (ex.: expoente inteiro literal) podem disparar; allow_conditional não habilita
 *        expansão condicional alguma. Não há canal público de warning.
 * @return Resultado de power_tree com hipóteses vazias quando allow_conditional é true;
 *         a entrada intacta quando é false.
 */
SYMMATH_API Expression power_expand(const Expression& expression, bool allow_conditional = false);
/**
 * @details Deninha potências sob hipóteses: distribui Pow de produto (e colapsa
 * potências aninhadas) via as guardas de power_tree e funde um Mul de raízes
 * quadradas cujos radicandos são provadamente positivos (declarados ou literais
 * racionais positivos) em uma única raiz do produto. Sem prova, a forma
 * permanece fiel — expoente fracionário sobre produto não distribui.
 * @param expression Expressão deninhada.
 * @param assumptions Hipóteses que habilitam distribuição e fusão de raízes.
 * @return Forma deninhada onde as guardas autorizam; entrada fiel caso contrário.
 */
SYMMATH_API Expression powdenest(const Expression& expression, const Assumptions& assumptions);
/**
 * @details Desaninha raízes aninhadas `√(a ± b√d)` e `∛(a ± b√d)` somente
 * com prova exata de sinal/ramo (DEC-02): `a`, `b`, `d` literais racionais,
 * `d > 0`, `a ≥ 0` e discriminante `a² - b²d` quadrado perfeito racional
 * (sqrt); para cbrt, além do cubo exato de `a² - d·b²`, o radicando deve
 * ser provadamente positivo (comparação exata `a²` vs `b²d`, ou
 * `positive` declarado do radicando, que substitui só essa prova).
 * Sem prova, a forma permanece fiel: raiz principal `√ ≥ 0` e cbrt
 * negativa (ramo real, DEC-04) nunca são deninhados por identidade
 * formal. `Assumptions` nunca substitui as condições exatas de
 * discriminante/cubo.
 * @param expression Expressão percorrida recursivamente (Hold/Inactive
 * inerte, como em `powdenest`).
 * @param assumptions Hipóteses consultadas só para a prova de positividade
 * do radicando cúbico.
 * @return Forma desaninhada onde a prova autoriza; entrada fiel caso
 * contrário.
 */
SYMMATH_API Expression denest_radical(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
