// Funcao de complexidade — valor tipado, sem strings.
//
// Em Simplify/FullSimplify a escolha entre formas candidatas eh decidida por um
// criterio numerico: quem devolve menor custo vence. Modelar isso como valor (e nao
// como regra escondida dentro do algoritmo) permite ao usuario trocar o criterio.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>

#include "symmath/core/expression.hpp"

namespace symmath {

// Menor custo = forma mais simples. Retorne -1 para rejeitar uma candidata.
SYMMATH_API using ComplexityFunction = std::function<long long(const Expression&)>;

// Criterios padrao disponiveis como valores.
SYMMATH_API ComplexityFunction node_count_cost();   // tamanho da AST (base do estimate atual)
SYMMATH_API ComplexityFunction leaf_count_cost();   // analogous a LeafCount do Wolfram

// Aplica um penalidade aditiva sobre outro criterio (ex.: penalizar potencias altas).
SYMMATH_API ComplexityFunction with_penalty(ComplexityFunction base,
                                std::function<long long(const Expression&)> penalty);

SYMMATH_API long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression);

// --- Orçamento de memória (alvo embarcado) ---------------------------------
//
// Contar nós NÃO é suficiente para um microcontrolador: cada nó carrega campos de todos os
// outros tipos e ainda aloca buffers filhos. Em x86-64 medimos sizeof(Node) = 192 bytes —
// números que só fazem sentido se o teto for expresso em BYTES.
//
// O valor devolvido é uma estimativa da representação ATUAL (não do heap real): soma
// sizeof(Node) + bloco de controle do ponteiro compartilhado + buffers de argumentos +
// comprimento dos identificadores + palavras das magnitudes. Serve para dimensionar e para
// cobrar orçamento; muda junto com a representação — o que é desejável, pois é exatamente
// essa mudança que se quer medir (compactar o nó deve aparecer aqui).
SYMMATH_API std::size_t estimate_footprint(const Expression& expression);

}  // namespace symmath
