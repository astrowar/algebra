// Funcao de complexidade — valor tipado, sem strings.
//
// Em Simplify/FullSimplify a escolha entre formas candidatas eh decidida por um
// criterio numerico: quem devolve menor custo vence. Modelar isso como valor (e nao
// como regra escondida dentro do algoritmo) permite ao usuario trocar o criterio.
#pragma once

#include <functional>

#include "symmath/core/expression.hpp"

namespace symmath {

// Menor custo = forma mais simples. Retorne -1 para rejeitar uma candidata.
using ComplexityFunction = std::function<long long(const Expression&)>;

// Criterios padrao disponiveis como valores.
ComplexityFunction node_count_cost();   // tamanho da AST (base do estimate atual)
ComplexityFunction leaf_count_cost();   // analogous a LeafCount do Wolfram

// Aplica um penalidade aditiva sobre outro criterio (ex.: penalizar potencias altas).
ComplexityFunction with_penalty(ComplexityFunction base,
                                std::function<long long(const Expression&)> penalty);

long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression);

}  // namespace symmath
