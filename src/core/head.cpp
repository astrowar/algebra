// ESQUELETO: identidade de cabecalho como valor tipado.
#include "symmath/core/head.hpp"

#include "internal/ast_args.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

Head Head::structural(NodeIdentity type) {
  Head head;
  head.kind_ = HeadKind::Structural;
  head.structural_type_ = type;
  return head;
}

Head Head::symbolic(Identifier symbol) {
  Head head;
  head.kind_ = HeadKind::Symbolic;
  head.symbol_ = std::move(symbol);
  return head;
}

Head Head::functional(const Expression& term) {
  Head head;
  head.kind_ = HeadKind::Functional;
  head.term_ = term;   // [CONSTREF] copia unica direta no membro (antes: param + move)
  return head;
}

NodeIdentity Head::structural_type() const {
  return kind_ == HeadKind::Structural ? structural_type_ : identity_of(NumericNodeType::Rational);
}

Identifier Head::symbolic_name() const {
  return kind_ == HeadKind::Symbolic ? symbol_ : Identifier();
}

Expression Head::functional_term() const {
  return kind_ == HeadKind::Functional ? term_ : Expression();
}

bool Head::operator==(const Head& other) const {
  if (kind_ != other.kind_) return false;
  switch (kind_) {
    case HeadKind::Structural: return structural_type_ == other.structural_type_;
    case HeadKind::Symbolic: return symbol_ == other.symbol_;
    case HeadKind::Functional: return expr_equal(term_, other.term_);
  }
  return false;
}

std::string_view head_kind_name(HeadKind kind) {
  switch (kind) {
    case HeadKind::Structural: return "structural";
    case HeadKind::Symbolic: return "symbolic";
    case HeadKind::Functional: return "functional";
  }
  return "?";
}

Head head(const Expression& expression) {
  // F2: ausencia nao pode se disfarcar de literal — head(Expression()) e entrada invalida
  // por construcao (mesma politica dos factories de Index: trap na fabrica). Consumidores
  // checam is_null() antes de despachar.
  if (expression.is_null()) reject("head: expressao nula nao tem cabecalho");
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn:
          // Funcoes elementares tem identidade tipada propria, nao simbolo.
          return Head::functional(expression);
        case FunctionalNodeType::Apply:
          // f[x, y]: a cabeca eh o termo aplicado.
          if (ast_arg_count(expression) > 0) return Head::functional(ast_arg_at(expression, 0));
          break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
          // Definicoes do usuario se prendem a esta identidade.
          return Head::symbolic(expression.symbol_identity());
        case AtomicNodeType::Count: break;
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
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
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
  // Lambda solto (sem Apply) cai em Structural: a definição não é um termo
  // funcional aplicável; Functional só via Fn ou arg0 de Apply (NI-21).
  return Head::structural(expression.type());
}

}  // namespace symmath
