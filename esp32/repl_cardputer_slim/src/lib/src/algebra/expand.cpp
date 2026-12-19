// Expand / ExpandAll — expansão algébrica real (distributiva).
//
// Construída SOBRE internal/poly_canon (forma canônica única): o polinômio inteiro é normalizado
// com canon_polynomial + registro de átomos e reconstruído em forma expandida. Formas fora do
// domínio polinomial (expoente fraco/negativo, Extended, Apply, Numeric aproximado...) são átomos
// honestos: permanecem intactos. Budget local contém explosão; ESTOURO NÃO rejeita a entrada —
// devolve-se expansão parcial via descida estrutural (limitação não é invalidade).
#include "symmath/algebra/expand.hpp"

#include <vector>

#include "algebra/expand_factor_detail.hpp"

namespace symmath {

namespace {

// Fallback honesto quando o polinômio inteiro não canonicaliza: desce nos filhos e reconstrói
// apenas cabeças cujos payloads são preservados sem ambiguidade (Add/Mul/Pow). Fn/Lambda e demais
// formas ficam intactas — corpos de função não são tocados pela expansão (decisão documentada).
Expression expand_children(const Expression& expression, const Assumptions& assumptions) {
  switch (expression.type()) {
    case NodeType::Add: {
      std::vector<Expression> terms;
      for (const Expression& term : expression.args()) terms.push_back(expand(term, assumptions));
      return make_add(terms);
    }
    case NodeType::Mul: {
      std::vector<Expression> factors;
      for (const Expression& factor : expression.args())
        factors.push_back(expand(factor, assumptions));
      return make_mul(factors);
    }
    case NodeType::Pow: {
      const auto args = expression.args();
      if (args.size() != 2) return expression;
      return make_pow(expand(args[0], assumptions), args[1]);
    }
    default:
      return expression;   // átomo honesto: nada a distribuir aqui
  }
}

// Bottom-up: expands primeiro os filhos (recursivamente), depois aplica a expansão canônica no nó
// remontado — é o que permite distribuir dentro de potências/produtos aninhados.
Expression expand_node(const Expression& expression, const Assumptions& assumptions) {
  switch (expression.type()) {
    case NodeType::Add: {
      std::vector<Expression> terms;
      for (const Expression& term : expression.args())
        terms.push_back(expand_node(term, assumptions));
      return expand(make_add(terms), assumptions);
    }
    case NodeType::Mul: {
      std::vector<Expression> factors;
      for (const Expression& factor : expression.args())
        factors.push_back(expand_node(factor, assumptions));
      return expand(make_mul(factors), assumptions);
    }
    case NodeType::Pow: {
      const auto args = expression.args();
      if (args.size() != 2) return expression;
      return expand(make_pow(expand_node(args[0], assumptions), args[1]), assumptions);
    }
    default:
      return expression;
  }
}

}  // namespace

Expression expand(const Expression& expression, const Assumptions& assumptions) {
  const auto normalized = ef::normalize(expression, assumptions);
  if (normalized) {
    const Expression rebuilt = ef::rebuild(normalized->poly, normalized->atoms);
    if (!rebuilt.is_null()) return rebuilt;
  }
  return expand_children(expression, assumptions);
}

Expression expand(const Expression& expression) { return expand(expression, Assumptions{}); }

Expression expand_all(const Expression& expression, const Assumptions& assumptions) {
  return expand_node(expression, assumptions);
}

Expression expand_all(const Expression& expression) {
  return expand_all(expression, Assumptions{});
}

// --- [B4] Canal adjunto de recusa ESTRUTURADA ---------------------------------------------
// Corpo reaproveita a MESMA implementacao da face pura (sem segunda verdade): a unica recusa real
// da familia é a entrada nula; tudo o mais e sucesso legitimo classe-L documentado no header.
FrontierReport expand_report(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  return FrontierReport{expand(expression, assumptions), FailureKind::None, nullptr};
}

FrontierReport expand_report(const Expression& expression) {
  return expand_report(expression, Assumptions{});
}

FrontierReport expand_all_report(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  return FrontierReport{expand_all(expression, assumptions), FailureKind::None, nullptr};
}

FrontierReport expand_all_report(const Expression& expression) {
  return expand_all_report(expression, Assumptions{});
}

}  // namespace symmath