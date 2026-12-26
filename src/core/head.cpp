// ESQUELETO: identidade de cabecalho como valor tipado.
#include "symmath/core/head.hpp"

#include "internal/ast_args.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

Head Head::structural(NodeType type) {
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

NodeType Head::structural_type() const {
  return kind_ == HeadKind::Structural ? structural_type_ : NodeType::Rational;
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
  switch (expression.type()) {
    case NodeType::Fn:
      // Funcoes elementares tem identidade tipada propria, nao simbolo.
      return Head::functional(expression);
    case NodeType::Apply: {
      // f[x, y]: a cabeca eh o termo aplicado.
      if (ast_arg_count(expression) > 0) return Head::functional(ast_arg_at(expression, 0));
      break;
    }
    case NodeType::Symbol:
    case NodeType::Constant:
      // Definicoes do usuario se prendem a esta identidade.
      return Head::symbolic(expression.symbol_identity());

    case NodeType::Rational:

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Lambda:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Extended:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:

    case NodeType::Numeric:
    default:
      break;
  }
  return Head::structural(expression.type());
}

// T04: cabecalhos Symbolic devem emergir da RewriteTable (definicoes por
// simbolo), mantendo Structural e Symbolic distinguiveis no casamento de padroes.

}  // namespace symmath
