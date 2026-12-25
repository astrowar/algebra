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
#include "symmath/core/rational_value.hpp"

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


/**
 * @details Constrói a expressão racional exata de um racional a partir de seu numerador e denominador (versão única; antes havia cópias idênticas em ode_exact.cpp e ode_special.cpp).
 * @param value racional a representar
 * @return expressão do racional.
 */
Expression rational_from_value(const Rational& value);

}  // namespace symmath
