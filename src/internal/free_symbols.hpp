#pragma once
// free_symbols.hpp — coleta de símbolos livres (versão única, binder-aware).
//
// Extraída de engine/term_apply.cpp: antes inequalities::ineq_collect_symbols
// tinha uma segunda implementação ingênua (sem respeito a binders de Lambda).
// Dono único aqui; consumidores usam internal::free_symbols_of.
#include <vector>

#include "internal/ast_args.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {
namespace internal {

/**
 * @details Indica se id aparece em ids.
 * @param ids Lista pesquisada.
 * @param id Identificador pesquisado.
 * @return true quando id aparece em ids.
 */
inline bool id_in(const std::vector<Identifier>& ids, const Identifier& id) {
  for (const Identifier& known : ids)
    if (known == id) return true;
  return false;
}

/**
 * @details Coleta os símbolos livres de uma expressão, respeitando parâmetros de Lambda.
 * @param expression Expressão percorrida.
 * @param bound Identificadores já ligados, excluídos da coleta.
 * @param out Símbolos livres coletados, sem duplicatas.
 * @note Em Lambda, apenas o corpo é analisado, com os parâmetros tratados como ligados.
 */
inline void collect_free_into(const Expression& expression,
                              const std::vector<Identifier>& bound,
                              std::vector<Identifier>& out) {
  if (expression.is_null()) return;
  if (expression.type() == identity_of(AtomicNodeType::Symbol)) {
    const Identifier id = expression.symbol_identity();
    if (!id_in(bound, id) && !id_in(out, id)) out.push_back(id);
    return;
  }
  if (expression.type() == identity_of(FunctionalNodeType::Lambda) && ast_arg_count(expression) > 0) {
    // Params sao binders; o corpo (ultimo operando) e analizado fora deles.
    std::vector<Identifier> inner = bound;
    const std::size_t count = ast_arg_count(expression);
    for (std::size_t i = 0; i + 1 < count; ++i)
      inner.push_back(ast_arg_at(expression, i).symbol_identity());
    collect_free_into(ast_arg_at(expression, count - 1), inner, out);
    return;
  }
  // Binders de calculo: Sum/Product ligam o indice (arg1[0]); Integral/Series
  // ligam a variavel (arg1). O corpo e analisado com o ligante ligado; limites,
  // ponto de expansao e ordem permanecem livres.
  if (is_any_of(expression.type(), CalculusNodeType::Sum, CalculusNodeType::Product) &&
      ast_arg_count(expression) == 2 && is_list(ast_arg_at(expression, 1)) &&
      ast_arg_count(ast_arg_at(expression, 1)) == 3) {
    const Expression index = ast_arg_at(ast_arg_at(expression, 1), 0);
    if (index.type() == identity_of(AtomicNodeType::Symbol)) {
      std::vector<Identifier> inner = bound;
      inner.push_back(index.symbol_identity());
      collect_free_into(ast_arg_at(expression, 0), inner, out);
      collect_free_into(ast_arg_at(ast_arg_at(expression, 1), 1), bound, out);
      collect_free_into(ast_arg_at(ast_arg_at(expression, 1), 2), bound, out);
      return;
    }
  }
  if (is_kind(expression.type(), CalculusNodeType::Integral) &&
      (ast_arg_count(expression) == 2 || ast_arg_count(expression) == 4)) {
    const Expression variable = ast_arg_at(expression, 1);
    if (variable.type() == identity_of(AtomicNodeType::Symbol)) {
      std::vector<Identifier> inner = bound;
      inner.push_back(variable.symbol_identity());
      collect_free_into(ast_arg_at(expression, 0), inner, out);
      for (std::size_t slot = 2; slot < ast_arg_count(expression); ++slot)
        collect_free_into(ast_arg_at(expression, slot), bound, out);
      return;
    }
  }
  if (is_kind(expression.type(), CalculusNodeType::Series) && ast_arg_count(expression) == 4) {
    const Expression variable = ast_arg_at(expression, 1);
    if (variable.type() == identity_of(AtomicNodeType::Symbol)) {
      std::vector<Identifier> inner = bound;
      inner.push_back(variable.symbol_identity());
      collect_free_into(ast_arg_at(expression, 0), inner, out);
      collect_free_into(ast_arg_at(expression, 2), bound, out);
      collect_free_into(ast_arg_at(expression, 3), bound, out);
      return;
    }
  }
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    collect_free_into(ast_arg_at(expression, i), bound, out);
}

/**
 * @details Coleta os símbolos livres de uma expressão.
 * @param expression Expressão percorrida.
 * @return Símbolos livres em ordem de primeira aparição, sem duplicatas.
 */
inline std::vector<Identifier> free_symbols_of(const Expression& expression) {
  std::vector<Identifier> out;
  collect_free_into(expression, {}, out);
  return out;
}

}  // namespace internal
}  // namespace symmath
