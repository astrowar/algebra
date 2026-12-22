// Percorrido por niveis compartilhado pela engine — unidade privada (nao e API publica).
//
// Regra unica de "onde aplicar" (LevelSpec) para replace_all, replace_at_levels, apply_at_levels,
// map/apply em composition e o motor de transform: cada modulo tinha a sua nocao de nivel; agora
// a traversal vive aqui uma vez, com reconstrucao da AST sem aliasing. Consumidores:
// engine-rewriting (patterns.cpp) e engine-runtime (composition/traversal/rules), ambos via
// include deste header — nenhuma duplicacao de walker entre os dois modulos.
#pragma once

#include <algorithm>
#include <functional>
#include <optional>

#include "symmath/core/expression.hpp"
#include "symmath/engine/traversal.hpp"

namespace symmath {

// Callback sobre cada no candidato (pre-order): recebe o no e sua profundidade (raiz = 0) e
// devolve a substituicao desejada, ou nullopt para manter o no original. O retorno nunca eh
// observado em lugar do arvore original: a funcao e pura e devolve uma arvore nova.
using LevelVisitor =
    std::function<std::optional<Expression>(const Expression&, long long depth)>;

// Reescreve os nos qualifying sob o LevelSpec e reconstrui a arvore. Sem qualificacoes, o
// resultado e estruturalmente igual a entrada (arvore NOVA, mesmo conteudo).
Expression rewrite_levels(const Expression& root, const LevelSpec& spec,
                          const LevelVisitor& visit);

// Variante POS-ORDER (adicao minima da fase engine-runtime): reescreve primeiro os filhos
// (niveis mais fundos) e so entao visita o no atual. Consumidor: EvaluationStrategy::
// LeftmostInnermost em definitions.cpp. A semantica de qualificacao e de retorno eh a mesma
// de rewrite_levels; o depth nao e exposto ao visit porque pos-ordem so interessa o proprio no.
using PostLevelVisitor = std::function<std::optional<Expression>(const Expression&)>;
Expression rewrite_postorder(const Expression& root, const LevelSpec& spec,
                             const PostLevelVisitor& visit);

//Indices lineares dos nos na ordem de percorrido (pre-order) — base de ReplacePart.
std::vector<const Node*> linear_index(const Expression& root);

// Pertinência estrutural numa lista de formas (igualdade de Expression).
// Antes vivia como cópia idêntica em engine/{definitions,rules}.cpp.
inline bool form_seen(const std::vector<Expression>& seen, const Expression& form) {
  return std::any_of(seen.begin(), seen.end(),
                     [&](const Expression& known) { return known == form; });
}

}  // namespace symmath