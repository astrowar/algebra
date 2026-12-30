// Funcao de complexidade — valor tipado, sem strings.
//
// Em Simplify/FullSimplify a escolha entre formas candidatas eh decidida por um
// criterio numerico: quem devolve menor custo vence. Modelar isso como valor (e nao
// como regra escondida dentro do algoritmo) permite ao usuario trocar o criterio.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>

#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression&

namespace symmath {

// Menor custo = forma mais simples. Retorne -1 para rejeitar uma candidata.
SYMMATH_API using ComplexityFunction = std::function<long long(const Expression&)>;

/**
 * @details Retorna o critério de custo pela contagem de nós.
 * @return Função de custo que conta os nós da expressão.
 */
SYMMATH_API ComplexityFunction node_count_cost();
/**
 * @details Retorna o critério de custo pela contagem de folhas.
 * @return Função de custo; hoje equivale à contagem de nós.
 */
SYMMATH_API ComplexityFunction leaf_count_cost();

/**
 * @details Combina um critério base com uma penalidade aditiva.
 * @param base Critério base.
 * @param penalty Penalidade adicional por expressão.
 * @return Critério combinado; resultado negativo vira -1, que rejeita a candidata.
 */
SYMMATH_API ComplexityFunction with_penalty(ComplexityFunction base,
                                std::function<long long(const Expression&)> penalty);

/**
 * @details Avalia um critério de custo sobre uma expressão.
 * @param cost Critério de custo.
 * @param expression Expressão avaliada.
 * @return Custo calculado; 0 quando o critério é vazio.
 * @note Menor custo é a forma mais simples; -1 rejeita uma candidata.
 */
SYMMATH_API long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression);

/**
 * @details Estima a ocupação em bytes da representação de uma expressão.
 * @param expression Expressão medida.
 * @return Estimativa somando nós, controle de posse, buffers e identificadores.
 * @note Estimativa da representação atual, não do heap real; serve para orçamento.
 */
SYMMATH_API std::size_t estimate_footprint(const Expression& expression);

}  // namespace symmath
