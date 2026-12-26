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

bool hold_mode_is_typed(const Expression& expression) {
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

  if (is_any_of(type, NumericNodeType::Rational, NumericNodeType::Approximate,
                NumericNodeType::Extended, LogicNodeType::Boolean))
    return arity == 0;
  if (is_any_of(type, AtomicNodeType::Symbol, AtomicNodeType::Constant))
    return arity == 0 && !expression.symbol_identity().empty();
  if (is_kind(type, NumericNodeType::Complex)) return arity == 2;
  if (is_kind(type, AlgebraicNodeType::Add) || is_kind(type, AlgebraicNodeType::Mul))
    return arity >= 1;
  if (is_kind(type, AlgebraicNodeType::Pow)) return arity == 2;
  if (is_kind(type, AlgebraicNodeType::RootOf)) {
    const auto index = ast_arg_at(expression, 1).try_rational();
    return arity == 2 && index.has_value() && index->sign() >= 0;
  }
  if (is_kind(type, FunctionalNodeType::Fn))
    return expression.fn_kind() != FnKind::None ||
           !expression.node()->fn_payload_ref().identity.empty();  // 0..n operandos, com discriminante
  if (is_kind(type, FunctionalNodeType::Lambda) || is_kind(type, FunctionalNodeType::Apply))
    return arity >= 1;
  if (is_kind(type, EvaluationNodeType::Hold)) return arity >= 1 && hold_mode_is_typed(expression);
  if (is_kind(type, EvaluationNodeType::Inactive)) return arity == 1;
  if (is_kind(type, StructuralNodeType::List)) return true;
  if (is_kind(type, StructuralNodeType::Piecewise)) return arity >= 2;
  if (is_kind(type, CalculusNodeType::Derivative))
    return arity == 2 && is_list(ast_arg_at(expression, 1));
  if (is_kind(type, CalculusNodeType::Integral)) return arity == 2 || arity == 4;
  if (is_kind(type, CalculusNodeType::Limit)) return arity == 2;  // (expressão, variável)
  if (is_kind(type, CalculusNodeType::Sum) || is_kind(type, CalculusNodeType::Product))
    return arity == 2 && is_list_of(ast_arg_at(expression, 1), 3);  // (índice, inferior, superior)
  if (is_kind(type, CalculusNodeType::Series)) return arity == 4;
  if (is_kind(type, LinearAlgebraNodeType::Matrix)) {
    for (std::size_t i = 0; i < arity; ++i) {
      if (!is_list(ast_arg_at(expression, i))) return false;
      if (i != 0 && ast_arg_count(ast_arg_at(expression, i)) != ast_arg_count(ast_arg_at(expression, 0)))
        return false;  // linhas retangulares: sem linhas de largura distinta
    }
    return true;
  }
  if (is_kind(type, LogicNodeType::Relation)) {
    const auto kind = relation_kind_of(expression);
    return arity == 2 && kind.has_value() && *kind != RelationKind::And &&
           *kind != RelationKind::Or && *kind != RelationKind::Not;
  }
  if (is_kind(type, LogicNodeType::LogicalOp)) {
    const auto kind = logic_op_of(expression);
    if (!kind.has_value()) return false;
    if (*kind == RelationKind::Not) return arity == 1;
    return arity >= 1 && (*kind == RelationKind::And || *kind == RelationKind::Or);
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
