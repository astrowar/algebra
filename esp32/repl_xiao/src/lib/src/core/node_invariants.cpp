// Verificação de invariantes da AST por NodeIdentity (docs/nodes_passo2.md §4/§9).
//
// Cada identidade real declara aridade e forma dos filhos; reservadas e
// inválidas nunca satisfazem. A classificação folha/com-filhos segue a
// tabela central de NodeProperties (só usada como fronteira aqui: folha
// escalar exige arity 0). Funções (Fn) aceitam qualquer aridade —
// abstract_function é um Fn com zero operandos.
#include "internal/ast_args.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/core/node/node_properties.hpp"

namespace symmath {

namespace {

bool is_list_of(const Expression& expression, std::size_t count) {
  return is_list(expression) && ast_arg_count(expression) == count;
}

bool hold_mode_is_rational_typed(const Expression& expression) {
  if (ast_arg_count(expression) == 0 ||
      ast_arg_at(expression, 0).type() != identity_of(NumericNodeType::Rational))
    return false;
  const Rational mode = ast_arg_at(expression, 0).rational_value();
  if (!mode.is_integer()) return false;
  const Integer raw = mode.numerator();
  if (!raw.fits_long_long()) return false;
  const long long value = raw.to_long_long();
  return value >= static_cast<long long>(HoldKind::None) &&
         value <= static_cast<long long>(HoldKind::Rest);
}

bool invariants_hold(const Expression& expression) {
  const NodeIdentity type = expression.type();
  if (!is_constructible_identity(type)) return false;
  const std::size_t arity = ast_arg_count(expression);

  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (type.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(type.subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
          return arity == 0;
        case NumericNodeType::Complex:
          return arity == 2;
        case NumericNodeType::SpecialFunction:  // reservado (já recusado acima)
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(type.subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
          return arity == 0 && !expression.symbol_identity().empty();
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(type.subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
          return arity >= 1;
        case AlgebraicNodeType::Pow:
          return arity == 2;
        case AlgebraicNodeType::RootOf: {
          const auto index = ast_arg_at(expression, 1).try_rational();
          return arity == 2 && index.has_value() && index->sign() >= 0;
        }
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(type.subtype)) {
        case FunctionalNodeType::Fn:
          return expression.fn_kind() != FnKind::None ||
                 !expression.node()->fn_payload_ref().identity.empty();  // 0..n operandos, com discriminante
        case FunctionalNodeType::Lambda: {
          if (arity < 1) return false;  // pelo menos o corpo (lista de parâmetros pode ser vazia)
          for (std::size_t i = 0; i + 1 < arity; ++i)
            if (ast_arg_at(expression, i).type() != identity_of(AtomicNodeType::Symbol)) return false;
          return true;
        }
        case FunctionalNodeType::Apply:
          return arity >= 1;
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(type.subtype)) {
        case EvaluationNodeType::Hold:
          return arity >= 1 && hold_mode_is_rational_typed(expression);
        case EvaluationNodeType::Inactive:
          return arity == 1;
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(type.subtype)) {
        case StructuralNodeType::List:
          return true;
        case StructuralNodeType::Piecewise:
          return arity >= 2;
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(type.subtype)) {
        case CalculusNodeType::Derivative: {
          // Duas formas: lista só-de-ordens (inteiros >= 0) ou pares (variável, ordem).
          if (arity != 2 || !is_list(ast_arg_at(expression, 1))) return false;
          for (std::size_t i = 0; i < ast_arg_count(ast_arg_at(expression, 1)); ++i) {
            const Expression element = ast_arg_at(ast_arg_at(expression, 1), i);
            if (is_list(element)) {
              if (ast_arg_count(element) != 2 ||
                  ast_arg_at(element, 0).type() != identity_of(AtomicNodeType::Symbol)) return false;
              const auto order = ast_arg_at(element, 1).try_rational();
              if (!order || !order->is_integer() || order->sign() < 0) return false;
            } else {
              const auto order = element.try_rational();
              if (!order || !order->is_integer() || order->sign() < 0) return false;
            }
          }
          return true;
        }
        case CalculusNodeType::Integral:
          return (arity == 2 || arity == 4) &&
                 ast_arg_at(expression, 1).type() == identity_of(AtomicNodeType::Symbol);
        case CalculusNodeType::Limit:  // (expressão, variável ligada)
          return arity == 2 && ast_arg_at(expression, 1).type() == identity_of(AtomicNodeType::Symbol);
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
          return arity == 2 && is_list_of(ast_arg_at(expression, 1), 3) &&
                 ast_arg_at(ast_arg_at(expression, 1), 0).type() == identity_of(AtomicNodeType::Symbol);
        case CalculusNodeType::Series: {
          if (arity != 4 || ast_arg_at(expression, 1).type() != identity_of(AtomicNodeType::Symbol))
            return false;
          const auto order = ast_arg_at(expression, 3).try_rational();
          return order.has_value() && order->is_integer() && order->sign() >= 0;
        }
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(type.subtype)) {
        case LinearAlgebraNodeType::Matrix: {
          if (arity == 0) return false;  // matriz vazia não é retangular útil
          for (std::size_t i = 0; i < arity; ++i) {
            if (!is_list(ast_arg_at(expression, i))) return false;
            if (i != 0 && ast_arg_count(ast_arg_at(expression, i)) != ast_arg_count(ast_arg_at(expression, 0)))
              return false;  // linhas retangulares: sem linhas de largura distinta
          }
          return true;
        }
        case LinearAlgebraNodeType::Tensor:  // reservado (já recusado acima)
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(type.subtype)) {
        case LogicNodeType::Boolean:
          return arity == 0;
        case LogicNodeType::Relation: {
          const auto kind = relation_kind_of(expression);
          return arity == 2 && kind.has_value() && *kind != RelationKind::And &&
                 *kind != RelationKind::Or && *kind != RelationKind::Not;
        }
        case LogicNodeType::LogicalOp: {
          const auto kind = logic_op_of(expression);
          if (!kind.has_value()) return false;
          if (*kind == RelationKind::Not) return arity == 1;
          return arity >= 2 && (*kind == RelationKind::And || *kind == RelationKind::Or);  // And/Or unários são identidade, não nó
        }
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada (já recusada acima)
    case NodeFamily::Count: break;
  }
  return false;
}

}  // namespace

bool node_invariants_hold(const Expression& expression) {
  if (expression.is_null()) return true;
  return invariants_hold(expression);
}

const char* invariant_violation(const Expression& expression) {
  if (node_invariants_hold(expression)) return nullptr;
  return "invariante de no violada";
}

}  // namespace symmath
