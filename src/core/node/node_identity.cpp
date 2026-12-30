// Consulta sobre NodeIdentity (docs/nodes.md §3, §8). Node::type já é
// NodeIdentity; aqui só vivem nomes, contagens e projeções. node_subtype_name
// valida família/subtipo via node_identity_count antes de qualquer
// static_cast para o enum da família.
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/expression.hpp"  // Expression completo + tipos de no (o header publico usa fwd.hpp)

#include <cstddef>
#include <cstdint>

namespace symmath {

namespace {

std::size_t family_subtype_count(NodeFamily family) {
  switch (family) {
    case NodeFamily::Numeric: return static_cast<std::size_t>(NumericNodeType::Count);
    case NodeFamily::Atomic: return static_cast<std::size_t>(AtomicNodeType::Count);
    case NodeFamily::Algebraic: return static_cast<std::size_t>(AlgebraicNodeType::Count);
    case NodeFamily::Functional: return static_cast<std::size_t>(FunctionalNodeType::Count);
    case NodeFamily::Evaluation: return static_cast<std::size_t>(EvaluationNodeType::Count);
    case NodeFamily::Structural: return static_cast<std::size_t>(StructuralNodeType::Count);
    case NodeFamily::Calculus: return static_cast<std::size_t>(CalculusNodeType::Count);
    case NodeFamily::LinearAlgebra: return static_cast<std::size_t>(LinearAlgebraNodeType::Count);
    case NodeFamily::Logic: return static_cast<std::size_t>(LogicNodeType::Count);
    case NodeFamily::Quantum: return static_cast<std::size_t>(QuantumNodeType::Count);
    case NodeFamily::Count: return 0;
  }
  return 0;
}

bool identity_in_range(NodeIdentity identity) {
  const std::size_t count = family_subtype_count(identity.family);
  return count > 0 && static_cast<std::size_t>(identity.subtype) < count;
}

bool family_is_valid(NodeFamily family) {
  return family != NodeFamily::Count &&
         static_cast<std::uint8_t>(family) < static_cast<std::uint8_t>(NodeFamily::Count);
}

bool subtype_in_range(NodeFamily family, std::uint16_t subtype) {
  if (!family_is_valid(family)) return false;
  const std::size_t count = family_subtype_count(family);
  // count inclui a sentinela Count da família: subtype < count exclui a própria
  // sentinela e todo valor extremo (ex.: 65535).
  return count > 0 && static_cast<std::size_t>(subtype) < count;
}

}  // namespace

NodeFamily family_of(const Expression& expression) {
  return expression.type().family;  // type() já recusa expressão nula via trap
}

std::size_t node_identity_count(NodeFamily family) {
  return family_subtype_count(family);
}

const char* node_family_name(NodeFamily family) {
  switch (family) {
    case NodeFamily::Numeric: return "numeric";
    case NodeFamily::Atomic: return "atomic";
    case NodeFamily::Algebraic: return "algebraic";
    case NodeFamily::Functional: return "functional";
    case NodeFamily::Evaluation: return "evaluation";
    case NodeFamily::Structural: return "structural";
    case NodeFamily::Calculus: return "calculus";
    case NodeFamily::LinearAlgebra: return "linear_algebra";
    case NodeFamily::Logic: return "logic";
    case NodeFamily::Quantum: return "quantum";
    case NodeFamily::Count: return "count";  // sentinela: nunca é família de um nó
  }
  return "?";
}

std::string_view node_subtype_name(NodeIdentity identity) {
  if (!identity_in_range(identity)) return "?";
  switch (identity.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(identity.subtype)) {
        case NumericNodeType::Rational: return "rational";
        case NumericNodeType::Complex: return "complex";
        case NumericNodeType::Approximate: return "approximate";
        case NumericNodeType::Extended: return "extended";
        case NumericNodeType::SpecialFunction: return "special_function";
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(identity.subtype)) {
        case AtomicNodeType::Symbol: return "symbol";
        case AtomicNodeType::Constant: return "constant";
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(identity.subtype)) {
        case AlgebraicNodeType::Add: return "add";
        case AlgebraicNodeType::Mul: return "mul";
        case AlgebraicNodeType::Pow: return "pow";
        case AlgebraicNodeType::RootOf: return "rootof";
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(identity.subtype)) {
        case FunctionalNodeType::Fn: return "fn";
        case FunctionalNodeType::Lambda: return "lambda";
        case FunctionalNodeType::Apply: return "apply";
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(identity.subtype)) {
        case EvaluationNodeType::Hold: return "hold";
        case EvaluationNodeType::Inactive: return "inactive";
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(identity.subtype)) {
        case StructuralNodeType::List: return "list";
        case StructuralNodeType::Piecewise: return "piecewise";
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(identity.subtype)) {
        case CalculusNodeType::Derivative: return "derivative";
        case CalculusNodeType::Integral: return "integral";
        case CalculusNodeType::Limit: return "limit";
        case CalculusNodeType::Sum: return "sum";
        case CalculusNodeType::Product: return "product";
        case CalculusNodeType::Series: return "series";
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(identity.subtype)) {
        case LinearAlgebraNodeType::Matrix: return "matrix";
        case LinearAlgebraNodeType::Tensor: return "tensor";
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(identity.subtype)) {
        case LogicNodeType::Boolean: return "boolean";
        case LogicNodeType::Relation: return "relation";
        case LogicNodeType::LogicalOp: return "logical_op";
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(identity.subtype)) {
        case QuantumNodeType::Commutator: return "commutator";
        case QuantumNodeType::AntiCommutator: return "anticommutator";
        case QuantumNodeType::Adjoint: return "adjoint";
        case QuantumNodeType::TensorProduct: return "tensor_product";
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return "?";
}

std::string node_identity_name(NodeIdentity identity) {
  const std::string_view subtype = node_subtype_name(identity);
  if (subtype == "?") return "?";
  return std::string(node_family_name(identity.family)) + '.' + std::string(subtype);
}

bool is_valid_family(NodeFamily family) { return family_is_valid(family); }

bool is_valid_subtype(NodeFamily family, std::uint16_t subtype) {
  return subtype_in_range(family, subtype);
}

bool is_valid(NodeIdentity identity) {
  return is_valid_subtype(identity.family, identity.subtype);
}

bool is_reserved_identity(NodeIdentity identity) {
  if (!is_valid(identity)) return false;
  switch (identity.family) {
    case NodeFamily::Numeric: return is_kind(identity, NumericNodeType::SpecialFunction);
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::Logic: return false;
    case NodeFamily::LinearAlgebra: return is_kind(identity, LinearAlgebraNodeType::Tensor);
    case NodeFamily::Quantum: return true;  // família inteira reservada
    case NodeFamily::Count: return false;
  }
  return false;
}

bool is_constructible_identity(NodeIdentity identity) {
  return is_valid(identity) && !is_reserved_identity(identity);
}

}  // namespace symmath
