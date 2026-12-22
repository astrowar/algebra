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
inline Expression nth_derivative(const Expression& expression, const Expression& variable,
                                 long long order) {
  Expression current = expression;
  for (long long k = 0; k < order; ++k) current = differentiate(current, variable);
  return current;
}

// Um passo de integração "aceito": resolvido e com forma fechada ou condicional.
inline bool integrable_step(const IntegrationResult& step) {
  return step.resolved() &&
         (step.status == IntegrationStatus::Closed || step.status == IntegrationStatus::Conditional);
}

// Prefixo comum das provas de resíduo zero das famílias de EDO: full_simplify, depois
// full_simplify(expand(...)) (produtos sobre somas ficam inertes em full_simplify sozinho).
// Tiers acima deste prefixo permanecem locais (families: só isto; special: + rodadas com
// domínio; exact: + normalize_powers/complex_expand/oráculo — fortalecer families é decisão
// de dono, não refatoração).
inline bool residual_zero_basic(const Expression& candidate) {
  if (candidate.is_null()) return false;
  if (expr_equal(full_simplify(candidate), number(0))) return true;
  return expr_equal(full_simplify(expand(candidate)), number(0));
}

// Coleta determinística dos identificadores de símbolo presentes na árvore
// (colisões de nomes; deduplicado, ordem de primeira ocorrência).
inline void collect_ids(const Expression& expression, std::vector<Identifier>& out) {
  if (!expression) return;
  if (auto identity = expression.try_symbol_identity()) {
    if (std::find(out.begin(), out.end(), *identity) == out.end()) out.push_back(*identity);
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    collect_ids(ast_arg_at(expression, ast_arg_i), out);
  }
}

// `count` constantes frescas C#k via o gerador da casa, garantidamente livres dos símbolos do
// escopo (puro/determinístico: sem contador global; duas chamadas iguais => mesmas famílias).
inline std::vector<std::pair<Identifier, Expression>> fresh_constants(
    const std::vector<Expression>& scope, unsigned long long count) {
  std::vector<Identifier> taken;
  for (const Expression& item : scope) collect_ids(item, taken);
  IdentifierGenerator generator(Identifier("C", Identifier::Origin::Generated), 1);
  std::vector<std::pair<Identifier, Expression>> constants;
  for (unsigned long long i = 0; i < count; ++i) {
    Identifier candidate = generator.generate();
    while (std::find(taken.begin(), taken.end(), candidate) != taken.end()) {
      generator = generator.advance();
      candidate = generator.generate();
    }
    taken.push_back(candidate);
    constants.emplace_back(candidate, symbol(candidate));
  }
  return constants;
}

}  // namespace symmath
