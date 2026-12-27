// ode_common.hpp — helpers compartilhados pelas famílias de EDO exatas
// (src/solver/ode_exact.cpp e src/solver/ode_families.cpp).
//
// NAO e API publica. Antes estes dois helpers viviam como cópias idênticas
// nos dois TUs; a especialização por família deve viver nos chamadores, não
// em duplicatas do esqueleto comum.
#pragma once

#include <algorithm>
#include <utility>
#include <vector>

#include "internal/ast_args.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/core/identifier_generator.hpp"

namespace symmath {

/**
 * @details Calcula a derivada n-ésima de uma expressão em relação a uma variável, por diferenciação iterada.
 * @param expression expressão a derivar
 * @param variable variável de diferenciação
 * @param order ordem da derivada; zero devolve a expressão original
 * @return derivada de ordem order.
 */
Expression nth_derivative(const Expression& expression, const Expression& variable,
                                 long long order);

/**
 * @details Indica se um passo de integração é aceito para uso como prova, isto é, resolvido e com forma fechada ou condicional.
 * @param step resultado da integração a julgar
 * @return true quando o passo está resolvido e em forma fechada ou condicional.
 */
bool integrable_step(const IntegrationResult& step);

/**
 * @details Verifica se um candidato é identicamente zero, tentando primeiro a simplificação completa e, se necessário, a simplificação após expansão.
 * @param candidate expressão candidata a resíduo
 * @return true quando o candidato simplifica identicamente para zero.
 */
bool residual_zero_basic(const Expression& candidate);

/**
 * @details Coleta, em ordem determinística de primeira ocorrência e sem duplicatas, os identificadores de símbolo presentes numa árvore de expressão.
 * @param expression árvore a percorrer
 * @param out vetor de saída que recebe os identificadores coletados
 */
void collect_ids(const Expression& expression, std::vector<Identifier>& out);

/**
 * @details Gera constantes frescas C#k garantidamente livres dos símbolos do escopo dado, de forma determinística e sem contador global.
 * @param scope expressões cujo escopo de símbolos deve ser evitado
 * @param count quantidade de constantes a gerar
 * @return pares identificador/símbolo das constantes geradas.
 */
std::vector<std::pair<Identifier, Expression>> fresh_constants(
    const std::vector<Expression>& scope, unsigned long long count);

// Normalização de Cauchy-Euler compartilhada (criterion a_k) — usada pela
// classificação (ode_classify.cpp) e disponível a outros classificadores de
// EDO linear: para Σ p_k(x)·y^(k) de ordem n e base U(x) (x, ou α·x+β),
// a_k = p_k/p_n · U^(n−k) deve ser independente de x. Independência é
// provada por canonicalização (cancel(simplify(...)) racional) ou, em
// fallback, por derivação (d/dx a_k ≡ 0) + avaliação num ponto onde U ≠ 0.
// No sucesso, coeffs devolve a_0..a_n (expressões racionais, a_n ≡ 1 por
// construção). Um fator comum h(x) nos p_k cancela na razão p_k/p_n, logo
// formas normalizadas, escalonadas, com fator comum, fatoradas e h(x)-escaladas
// são todas a mesma normalização — sem casos especiais.
struct EulerCoeffNormalization {
  bool ok = false;
  std::vector<Expression> coeffs;  // a_0..a_n, racionais; a_n == 1 quando ok
};

/**
 * @details Normaliza coeficientes p_0..p_n de uma EDO linear pelo critério a_k = p_k/p_n · U^(n−k), exigindo independência de x para cada k.
 * @param coeff_by_order coeficientes p_k em ordem crescente (nulos tratados como 0)
 * @param max_order ordem n da EDO (≥ 1)
 * @param base base U(x): variável independente ou α·x+β (deslocada)
 * @param variable variável independente (derivação / avaliação de ponto)
 * @return normalização com a_0..a_n quando todos os a_k são constantes racionais; ok falso caso contrário.
 */
EulerCoeffNormalization try_normalize_euler_coeffs(
    const std::vector<Expression>& coeff_by_order, long long max_order,
    const Expression& base, const Expression& variable);


}  // namespace symmath
