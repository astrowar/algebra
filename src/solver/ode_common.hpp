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

// Derivada n-ésima iterada de `expression` em relação a `variable`.
Expression nth_derivative(const Expression& expression, const Expression& variable,
                                 long long order);

// Um passo de integração "aceito": resolvido e com forma fechada ou condicional.
bool integrable_step(const IntegrationResult& step);

// Prefixo comum das provas de resíduo zero das famílias de EDO: full_simplify, depois
// full_simplify(expand(...)) (produtos sobre somas ficam inertes em full_simplify sozinho).
// Tiers acima deste prefixo permanecem locais (families: só isto; special: + rodadas com
// domínio; exact: + normalize_powers/complex_expand/oráculo — fortalecer families é decisão
// de dono, não refatoração).
bool residual_zero_basic(const Expression& candidate);

// Coleta determinística dos identificadores de símbolo presentes na árvore
// (colisões de nomes; deduplicado, ordem de primeira ocorrência).
void collect_ids(const Expression& expression, std::vector<Identifier>& out);

// `count` constantes frescas C#k via o gerador da casa, garantidamente livres dos símbolos do
// escopo (puro/determinístico: sem contador global; duas chamadas iguais => mesmas famílias).
std::vector<std::pair<Identifier, Expression>> fresh_constants(
    const std::vector<Expression>& scope, unsigned long long count);

}  // namespace symmath
