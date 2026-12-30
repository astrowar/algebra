// Tabela central de NodeProperties por NodeIdentity (docs/nodes.md §5, §8).
// Uma entrada por identidade mapeada; subtipos reservados caem em None.
// Alterar uma flag aqui muda todos os consumidores — por isso as decisões
// "depende" viram ausência de flag.
#include "symmath/core/node/node_properties.hpp"
#include "symmath/core/expression.hpp"  // Expression completo + tipos de no (o header publico usa fwd.hpp)

namespace symmath {

namespace {

NodeProperty numeric_properties(NumericNodeType subtype) {
  switch (subtype) {
    case NumericNodeType::Rational:
      return NodeProperty::Numeric | NodeProperty::Evaluatable;
    case NumericNodeType::Complex:
      return NodeProperty::HasChildren | NodeProperty::Numeric | NodeProperty::Evaluatable;
    case NumericNodeType::Approximate:
      return NodeProperty::Numeric | NodeProperty::Evaluatable;
    case NumericNodeType::Extended:
      // +-infinito / indeterminado — não são números (sem Numeric).
      return NodeProperty::Evaluatable;
    case NumericNodeType::SpecialFunction:
    case NumericNodeType::Count:
      return NodeProperty::None;  // RESERVADO: sem construtor real
  }
  return NodeProperty::None;
}

NodeProperty atomic_properties(AtomicNodeType subtype) {
  switch (subtype) {
    case AtomicNodeType::Symbol:
    case AtomicNodeType::Constant:
      // Sem filhos; comutatividade depende do domínio (ausência de flag).
      return NodeProperty::Evaluatable;
    case AtomicNodeType::Count:
      return NodeProperty::None;
  }
  return NodeProperty::None;
}

NodeProperty algebraic_properties(AlgebraicNodeType subtype) {
  switch (subtype) {
    case AlgebraicNodeType::Add:
      return NodeProperty::Commutative | NodeProperty::Associative |
             NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case AlgebraicNodeType::Mul:
      // Associativa, mas NÃO comutativa em geral (operadores não comutativos).
      return NodeProperty::Associative | NodeProperty::HasChildren |
             NodeProperty::Evaluatable;
    case AlgebraicNodeType::Pow:
      return NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case AlgebraicNodeType::RootOf:
      // Polinômio interno é átomo opaco: a dummy é variável ligada (NI-09).
      return NodeProperty::HasChildren | NodeProperty::Evaluatable | NodeProperty::HasBoundVars;
    case AlgebraicNodeType::Count:
      return NodeProperty::None;
  }
  return NodeProperty::None;
}

NodeProperty functional_properties(FunctionalNodeType subtype) {
  switch (subtype) {
    case FunctionalNodeType::Fn:
      return NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case FunctionalNodeType::Lambda:
      // Parâmetros ligados + corpo; definição, não valor avaliável.
      return NodeProperty::HasChildren | NodeProperty::HasBoundVars;
    case FunctionalNodeType::Apply:
      return NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case FunctionalNodeType::Count:
      return NodeProperty::None;
  }
  return NodeProperty::None;
}

NodeProperty evaluation_properties(EvaluationNodeType subtype) {
  switch (subtype) {
    case EvaluationNodeType::Hold:
      // Segura os argumentos conforme HoldKind; avaliação não desce neles.
      return NodeProperty::HasChildren | NodeProperty::HoldsArguments;
    case EvaluationNodeType::Inactive:
      // Forma inerte, sem segurar argumentos; nunca executada.
      return NodeProperty::HasChildren;
    case EvaluationNodeType::Count:
      return NodeProperty::None;
  }
  return NodeProperty::None;
}

NodeProperty structural_properties(StructuralNodeType subtype) {
  switch (subtype) {
    case StructuralNodeType::List:
      // Sequência ordenada; aridade livre (pode ser vazia).
      return NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case StructuralNodeType::Piecewise:
      // Pares (condição, valor) + padrão opcional.
      return NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case StructuralNodeType::Count:
      return NodeProperty::None;
  }
  return NodeProperty::None;
}

NodeProperty calculus_properties(CalculusNodeType subtype) {
  switch (subtype) {
    case CalculusNodeType::Derivative:
      // Sem variável ligada explícita no payload (ordens são uma lista).
      return NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case CalculusNodeType::Integral:
    case CalculusNodeType::Limit:
    case CalculusNodeType::Sum:
    case CalculusNodeType::Product:
    case CalculusNodeType::Series:
      // Variável de integração/limite, índice ligado ou variável de expansão.
      return NodeProperty::HasChildren | NodeProperty::HasBoundVars |
             NodeProperty::Evaluatable;
    case CalculusNodeType::Count:
      return NodeProperty::None;
  }
  return NodeProperty::None;
}

NodeProperty linear_algebra_properties(LinearAlgebraNodeType subtype) {
  switch (subtype) {
    case LinearAlgebraNodeType::Matrix:
      return NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case LinearAlgebraNodeType::Tensor:
    case LinearAlgebraNodeType::Count:
      return NodeProperty::None;  // Tensor RESERVADO
  }
  return NodeProperty::None;
}

NodeProperty logic_properties(LogicNodeType subtype) {
  switch (subtype) {
    case LogicNodeType::Boolean:
      return NodeProperty::Evaluatable;
    case LogicNodeType::Relation:
    case LogicNodeType::LogicalOp:
      return NodeProperty::HasChildren | NodeProperty::Evaluatable;
    case LogicNodeType::Count:
      return NodeProperty::None;
  }
  return NodeProperty::None;
}

}  // namespace

NodeProperty getNodeProperties(NodeIdentity identity) {
  // Família/subtipo fora do enum (inclusive sentinelas Count) → None.
  if (identity.family == NodeFamily::Count ||
      static_cast<std::size_t>(identity.subtype) >= node_identity_count(identity.family))
    return NodeProperty::None;
  switch (identity.family) {
    case NodeFamily::Numeric:
      return numeric_properties(static_cast<NumericNodeType>(identity.subtype));
    case NodeFamily::Atomic:
      return atomic_properties(static_cast<AtomicNodeType>(identity.subtype));
    case NodeFamily::Algebraic:
      return algebraic_properties(static_cast<AlgebraicNodeType>(identity.subtype));
    case NodeFamily::Functional:
      return functional_properties(static_cast<FunctionalNodeType>(identity.subtype));
    case NodeFamily::Evaluation:
      return evaluation_properties(static_cast<EvaluationNodeType>(identity.subtype));
    case NodeFamily::Structural:
      return structural_properties(static_cast<StructuralNodeType>(identity.subtype));
    case NodeFamily::Calculus:
      return calculus_properties(static_cast<CalculusNodeType>(identity.subtype));
    case NodeFamily::LinearAlgebra:
      return linear_algebra_properties(static_cast<LinearAlgebraNodeType>(identity.subtype));
    case NodeFamily::Logic:
      return logic_properties(static_cast<LogicNodeType>(identity.subtype));
    case NodeFamily::Quantum:
      return NodeProperty::None;  // família inteira RESERVADA
    case NodeFamily::Count:
      return NodeProperty::None;
  }
  return NodeProperty::None;
}

bool hasProperty(NodeIdentity identity, NodeProperty property) {
  if (property == NodeProperty::None) return false;
  return (getNodeProperties(identity) & property) != NodeProperty::None;
}

}  // namespace symmath
