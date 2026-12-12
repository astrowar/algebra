// Formatador: dump prefixado deterministico. E a unica unidade que converte a AST
// em texto; ele le os campos tipados e nunca o contrario.
#include "symmath/core/format.hpp"

#include <sstream>

namespace symmath {

namespace {

void dump(const Expression& expression, std::ostringstream& os) {
  if (expression.is_null()) {
    os << "<null>";
    return;
  }
  switch (expression.type()) {
    case NodeType::Rational:
      os << expression.rational_value();
      break;
    case NodeType::Symbol:
    case NodeType::Constant:
      os << std::string_view(expression.symbol_identity().text());
      break;
    case NodeType::Add:
    case NodeType::Mul: {
      os << node_type_name(expression.type()) << "(";
      const auto args = expression.args();
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (i) os << ",";
        dump(args[i], os);
      }
      os << ")";
      break;
    }
    case NodeType::Pow: {
      const auto args = expression.args();
      os << "pow(";
      dump(args[0], os);
      os << ",";
      dump(args[1], os);
      os << ")";
      break;
    }
    case NodeType::Fn: {
      // Funcao do catalogo imprime o nome tipado; funcao do usuario imprime sua identidade.
      os << (is_custom_function(expression) ? std::string_view(custom_function_name(expression).text())
                                           : std::string(fn_kind_name(expression.fn_kind())));
      os << "(";
      const auto args = expression.args();
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (i) os << ",";
        dump(args[i], os);
      }
      os << ")";
      break;
    }
    case NodeType::Hold: {
      os << "hold(";
      const auto args = expression.args();
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (i) os << ",";
        dump(args[i], os);
      }
      os << ")";
      break;
    }
    case NodeType::Derivative: {
      const auto args = expression.args();
      os << "derivative(";
      dump(args[0], os);
      os << ",";
      dump(args[1], os);   // lista de ordens
      os << ")";
      break;
    }
    case NodeType::RootOf: {
      const auto args = expression.args();
      os << "rootof(";
      dump(args[0], os);
      os << ",";
      dump(args[1], os);
      os << ")";
      break;
    }
    case NodeType::Numeric: {
      // Marca explicitamente que é aproximado: "~" evita que o visor confunda com exato.
      os << "~";
      os << Numeric{expression.numeric_payload()}.to_string(kDisplayDecimals);
      break;
    }
    case NodeType::Complex: {
      // Notação matemática quando a forma é legível: `3+4i`, `3-4i`, `4i`, `-2`.
      // A decisão é local e honesta: só colapsamos quando as partes são literais conhecíveis;
      // caso contrário imprimos a estrutura, porque inferir zero a partir de expressão arbitrária
      // exigiria prova (D28) e fingir simplificação é exatamente o que este projeto não faz.
      const auto parts = expression.args();
      const Expression& re = parts[0];
      const Expression& im = parts[1];
      const bool im_literal_zero = im.type() == NodeType::Rational && im.rational_value().is_zero();
      if (im_literal_zero) {
        dump(re, os);
        break;
      }
      dump(re, os);
      // Sinal explícito só quando a parte é literal: afirmar que uma expressão genérica é negativa
      // exigiria prova (D28). Sem ela imprimimos o operador neutro em vez de chutar.
      const bool negative_literal =
          im.type() == NodeType::Rational && im.rational_value().is_negative();
      if (negative_literal) {
        os << "-";
        // Imprime a MAGNITUDE, não o nó negativo: `-im` construiria mul(-1, x), que polui o
        // dump e esconde que se trata de um escalar.
        dump(number(-im.rational_value().numerator()), os);
      } else {
        os << "+";
        dump(im, os);
      }
      os << "i";
      break;
    }
    case NodeType::Extended: {
      os << extended_kind_name(expression.node()->extended);
      break;
    }
    case NodeType::Inactive: {
      const auto args = expression.args();
      os << "inactive(";
      dump(args[0], os);
      os << ")";
      break;
    }
    case NodeType::Piecewise: {
      const auto args = expression.args();
      os << "piecewise(";
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (i) os << ",";
        dump(args[i], os);
      }
      os << ")";
      break;
    }
    case NodeType::List: {
      os << "list(";
      const auto args = expression.args();
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (i) os << ",";
        dump(args[i], os);
      }
      os << ")";
      break;
    }
    case NodeType::Lambda:
    case NodeType::Apply: {
      os << node_type_name(expression.type()) << "(";
      const auto args = expression.args();
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (i) os << ",";
        dump(args[i], os);
      }
      os << ")";
      break;
    }
  }
}

const char* predicate_label(PredicateKind kind) {
  switch (kind) {
    case PredicateKind::Real: return "real";
    case PredicateKind::Integer: return "integer";
    case PredicateKind::Positive: return "positive";
    case PredicateKind::Nonzero: return "nonzero";
    case PredicateKind::Greater: return "greater";
    case PredicateKind::Less: return "less";
    case PredicateKind::Equal: return "equal";
  }
  return "?";
}

}  // namespace

std::string format(const Expression& expression) {
  std::ostringstream os;
  dump(expression, os);
  return os.str();
}

std::size_t format_into(const Expression& expression, char* buffer, std::size_t capacity) {
  // Mede primeiro com um stringstream (allocação happens AQUI, fora do caminho embarcado: o alvo
  // usa esta função justamente para não pagar por ela). Buffer insuficiente devolve o tamanho
  // exigido sem escrever parcial — output truncado passaria por sucesso num visor de calculadora.
  std::ostringstream measured;
  dump(expression, measured);
  const std::size_t required = measured.str().size();

  if (buffer == nullptr || capacity == 0) return required;
  if (capacity < required + 1) return required;   // espaço para terminator incluído

  const std::string text = measured.str();
  for (std::size_t i = 0; i < text.size(); ++i) buffer[i] = text[i];
  buffer[text.size()] = '\0';
  return required;
}

std::string format(const Assumption& assumption) {
  std::ostringstream os;
  os << predicate_label(assumption.kind) << "(";
  switch (assumption.kind) {
    case PredicateKind::Real:
    case PredicateKind::Integer:
    case PredicateKind::Positive:
    case PredicateKind::Nonzero:
      dump(assumption.subject, os);
      break;
    case PredicateKind::Greater:
    case PredicateKind::Less:
    case PredicateKind::Equal:
      dump(assumption.lhs, os);
      os << (assumption.kind == PredicateKind::Equal ? "==" : ",");
      dump(assumption.rhs, os);
      break;
  }
  os << ")";
  return os.str();
}

std::string format(const Assumptions& assumptions) {
  std::ostringstream os;
  for (std::size_t i = 0; i < assumptions.items().size(); ++i) {
    if (i) os << ", ";
    os << format(assumptions.items()[i]);
  }
  return os.str();
}

std::string join(const std::initializer_list<Expression>& expressions,
                 const std::string& separator) {
  std::ostringstream os;
  bool first = true;
  for (const auto& expression : expressions) {
    if (!first) os << separator;
    first = false;
    os << format(expression);
  }
  return os.str();
}

std::ostream& operator<<(std::ostream& os, const Expression& expression) {
  return os << format(expression);
}

}  // namespace symmath
