// binders.hpp — tabela ÚNICA de ligantes de cálculo (Sum/Product, Integral,
// Series, Limit). Posicionamento dos filhos por identidade, já usado por
// free_symbols, mentions_symbol, substitute, alpha_equivalent e pelas
// substituições locais (term_apply, arith_fold). Antes cada consumidor tinha
// sua cópia parcial; Limit (aridade 2: corpo, variável) ficou de fora de
// todas. RootOf NÃO é binder posicional: o polinômio interno é átomo opaco
// (variável dummy ligada — ver limit_detail::mentions_free), tratado à parte.
#pragma once

#include "symmath/core/expression.hpp"

namespace symmath {

enum class BinderShape { None, SumProduct, Integral, Series, Limit };

struct BinderInfo {
  BinderShape shape = BinderShape::None;
  Expression binder;  // nó Symbol ligado (vazio quando shape == None)
};

inline bool calculus_binder(const Expression& expr, BinderInfo& out) {
  out = BinderInfo{};
  if (expr.is_null()) return false;
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational: break;
        case NumericNodeType::Complex: break;
        case NumericNodeType::Approximate: break;
        case NumericNodeType::Extended: break;
        case NumericNodeType::SpecialFunction: break;
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol: break;
        case AtomicNodeType::Constant: break;
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: break;
        case AlgebraicNodeType::Mul: break;
        case AlgebraicNodeType::Pow: break;
        case AlgebraicNodeType::RootOf: break;
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn: break;
        case FunctionalNodeType::Lambda: break;
        case FunctionalNodeType::Apply: break;
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold: break;
        case EvaluationNodeType::Inactive: break;
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List: break;
        case StructuralNodeType::Piecewise: break;
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
        case CalculusNodeType::Derivative: break;
        case CalculusNodeType::Integral: {

    const Expression binder = ast_arg_at(expr, 1);
    if (binder.type() != identity_of(AtomicNodeType::Symbol)) return false;
    out = BinderInfo{BinderShape::Integral, binder};
    return true;
        }
          break;
        case CalculusNodeType::Limit: {

    const Expression binder = ast_arg_at(expr, 1);
    if (binder.type() != identity_of(AtomicNodeType::Symbol)) return false;
    out = BinderInfo{BinderShape::Limit, binder};
    return true;
        }
          break;
        case CalculusNodeType::Sum: {

    const Expression binder = ast_arg_at(ast_arg_at(expr, 1), 0);
    if (binder.type() != identity_of(AtomicNodeType::Symbol)) return false;
    out = BinderInfo{BinderShape::SumProduct, binder};
    return true;
        }
          break;
        case CalculusNodeType::Product: {

    const Expression binder = ast_arg_at(ast_arg_at(expr, 1), 0);
    if (binder.type() != identity_of(AtomicNodeType::Symbol)) return false;
    out = BinderInfo{BinderShape::SumProduct, binder};
    return true;
        }
          break;
        case CalculusNodeType::Series: {

    const Expression binder = ast_arg_at(expr, 1);
    if (binder.type() != identity_of(AtomicNodeType::Symbol)) return false;
    out = BinderInfo{BinderShape::Series, binder};
    return true;
        }
          break;
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix: break;
        case LinearAlgebraNodeType::Tensor: break;
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean: break;
        case LogicNodeType::Relation: break;
        case LogicNodeType::LogicalOp: break;
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(expr.type().subtype)) {
        case QuantumNodeType::Commutator: break;
        case QuantumNodeType::AntiCommutator: break;
        case QuantumNodeType::Adjoint: break;
        case QuantumNodeType::TensorProduct: break;
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return false;
}

// Índices de filhos LIVRES (topo, exceto Sum/Product, cujos livres são os
// subslots 1 e 2 da List de arg1). O corpo é sempre arg0 e é o único slot
// analisado com o ligante ligado.
inline std::vector<std::size_t> binder_free_slots(const BinderInfo& info) {
  switch (info.shape) {
    case BinderShape::SumProduct: return {1, 2};  // subslots da List (arg1)
    case BinderShape::Integral: return {2, 3};    // limites (definido)
    case BinderShape::Series: return {2, 3};      // ponto de expansão e ordem
    case BinderShape::Limit: return {};           // (corpo, variável): sem livres
    case BinderShape::None: return {};
  }
  return {};
}

}  // namespace symmath
