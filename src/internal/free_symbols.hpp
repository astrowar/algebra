#pragma once
// free_symbols.hpp — coleta de símbolos livres (versão única, binder-aware).
//
// Extraída de engine/term_apply.cpp: antes inequalities::ineq_collect_symbols
// tinha uma segunda implementação ingênua (sem respeito a binders de Lambda).
// Dono único aqui; consumidores usam internal::free_symbols_of.
#include <vector>

#include "internal/ast_args.hpp"
#include "internal/binders.hpp"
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
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol: {
          const Identifier id = expression.symbol_identity();
          if (!id_in(bound, id) && !id_in(out, id)) out.push_back(id);
          return;
        }
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Lambda: {
          if (ast_arg_count(expression) > 0) {
            // Params sao binders; o corpo (ultimo operando) e analizado fora deles.
            std::vector<Identifier> inner = bound;
            const std::size_t count = ast_arg_count(expression);
            for (std::size_t i = 0; i + 1 < count; ++i)
              inner.push_back(ast_arg_at(expression, i).symbol_identity());
            collect_free_into(ast_arg_at(expression, count - 1), inner, out);
            return;
          }
          break;
        }
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        // RootOf e valor atomico: o polinomio interno tem variavel dummy ligada
        // (RootOf{x^2-2, 1} nao tem x livre) — nao desce em nenhum filho.
        case AlgebraicNodeType::RootOf: return;
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  // Binders de calculo (tabela unica em binders.hpp): Sum/Product ligam o
  // indice (arg1[0]); Integral/Series/Limit ligam a variavel (arg1). O corpo
  // (arg0) e analisado com o ligante ligado; limites/ponto/ordem sao livres.
  BinderInfo binder_info;
  if (calculus_binder(expression, binder_info)) {
    std::vector<Identifier> inner = bound;
    inner.push_back(binder_info.binder.symbol_identity());
    collect_free_into(ast_arg_at(expression, 0), inner, out);
    if (binder_info.shape == BinderShape::SumProduct) {
      collect_free_into(ast_arg_at(ast_arg_at(expression, 1), 1), bound, out);
      collect_free_into(ast_arg_at(ast_arg_at(expression, 1), 2), bound, out);
    } else {
      for (const std::size_t slot : binder_free_slots(binder_info))
        if (slot < ast_arg_count(expression))
          collect_free_into(ast_arg_at(expression, slot), bound, out);
    }
    return;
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
