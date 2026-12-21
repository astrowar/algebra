// Expand / ExpandAll — expansão algébrica real (distributiva).
//
// Construída SOBRE internal/poly_canon (forma canônica única): o polinômio inteiro é normalizado
// com canon_polynomial + registro de átomos e reconstruído em forma expandida. Formas fora do
// domínio polinomial (expoente fraco/negativo, Extended, Apply, Numeric aproximado...) são átomos
// honestos: permanecem intactos. Budget local contém explosão; ESTOURO NÃO rejeita a entrada —
// devolve-se expansão parcial via descida estrutural (limitação não é invalidade).
#include "symmath/algebra/expand.hpp"

#include <functional>
#include <utility>
#include <vector>

#include "algebra/expand_factor_detail.hpp"
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"

namespace symmath {

namespace {

// Fallback honesto quando o polinômio inteiro não canonicaliza: desce nos filhos e reconstrói
// apenas cabeças cujos payloads são preservados sem ambiguidade (Add/Mul/Pow). Fn/Lambda e demais
// formas ficam intactas — corpos de função não são tocados pela expansão (decisão documentada).
Expression expand_children(const Expression& expression, const Assumptions& assumptions) {
  switch (expression.type()) {
    case NodeType::Add: {
      std::vector<Expression> terms;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
        terms.push_back(expand(ast_arg_at(expression, i), assumptions));
      return make_add(terms);
    }
    case NodeType::Mul: {
      std::vector<Expression> factors;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
        factors.push_back(expand(ast_arg_at(expression, i), assumptions));
      return make_mul(factors);
    }
    case NodeType::Pow: {
      if (ast_arg_count(expression) != 2) return expression;
      return make_pow(expand(ast_arg_at(expression, 0), assumptions), ast_arg_at(expression, 1));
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
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
        terms.push_back(expand_node(ast_arg_at(expression, i), assumptions));
      return expand(make_add(terms), assumptions);
    }
    case NodeType::Mul: {
      std::vector<Expression> factors;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
        factors.push_back(expand_node(ast_arg_at(expression, i), assumptions));
      return expand(make_mul(factors), assumptions);
    }
    case NodeType::Pow: {
      if (ast_arg_count(expression) != 2) return expression;
      return expand(make_pow(expand_node(ast_arg_at(expression, 0), assumptions),
                             ast_arg_at(expression, 1)),
                    assumptions);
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

// --- PiecewiseExpand ----------------------------------------------------------
// Distribui aritmetica sobre os casos do Piecewise (medido no oraculo 12.3:
// 2*Piecewise[{{x,x>0},{-x,x<=0}}] -> Piecewise[{{-2x,x<=0}},2x]; aqui as
// condicoes e a ordem dos casos sao PRESERVADAS — nao se move o ultimo caso
// para `otherwise`, que seria uma reordenacao sem ganho semantico). Cada caso
// e representado por (has_condition, condition, value): o `otherwise` e um
// caso sem condicao, o que unifica a distribuicao e o produto cartesiano.
namespace {

struct PwCase {
  bool has_condition = false;
  Expression condition;
  Expression value;
};

// Divide os args de um no Piecewise (pares + `otherwise` opcional no fim).
bool split_piecewise(const Expression& expression, std::vector<PwCase>* cases) {
  if (!is_piecewise(expression)) return false;
  const std::size_t arg_count = ast_arg_count(expression);
  if (arg_count == 0) return false;
  const std::size_t pair_count = arg_count % 2u == 1u ? arg_count - 1u : arg_count;
  if (pair_count == 0u) return false;
  cases->clear();
  for (std::size_t i = 0; i < pair_count; i += 2u)
    cases->push_back(PwCase{true, ast_arg_at(expression, i), ast_arg_at(expression, i + 1u)});
  if (arg_count % 2u == 1u)
    cases->push_back(PwCase{false, Expression(), ast_arg_at(expression, arg_count - 1)});
  return true;
}

Expression rebuild_piecewise(const std::vector<PwCase>& cases) {
  std::vector<Expression> pairs;
  Expression otherwise;
  for (const PwCase& c : cases) {
    if (c.has_condition) {
      pairs.push_back(c.condition);
      pairs.push_back(c.value);
    } else {
      otherwise = c.value;
    }
  }
  return piecewise(pairs, otherwise);
}

Expression apply_others(const std::vector<Expression>& others, const Expression& value,
                        bool mul) {
  // Achatamento de mesma cabeca + dobra de coeficiente racional no Mul: o
  // valor do caso ja pode ser Mul/Add (ex.: -x e mul(-1,x)) e make_* nao
  // achata nem dobra, entao o splice e a dobra acontecem aqui. Valor primeiro:
  // e a ordem que as fabricas canonicas (mul/add) produzem em uso normal.
  std::vector<Expression> terms;
  // Splice RECURSIVO: mul(mul(-1,x), 2) (produto de Piecewise) achata em dois niveis.
  const std::function<void(const Expression&)> splice = [&](const Expression& term) {
    if ((mul && term.type() == NodeType::Mul) || (!mul && term.type() == NodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(term); ++i) splice(ast_arg_at(term, i));
    } else {
      terms.push_back(term);
    }
  };
  splice(value);
  for (const Expression& other : others) splice(other);
  if (!mul) {
    std::vector<Expression> nonzero_terms;
    for (const Expression& term : terms) {
      const auto rat = term.try_rational();
      if (!rat.has_value() || !rat->is_zero()) nonzero_terms.push_back(term);
    }
    if (nonzero_terms.empty()) return number(0);
    return nonzero_terms.size() == 1u ? nonzero_terms.front() : make_add(nonzero_terms);
  }
  Rational coefficient(1);
  std::vector<Expression> non_numeric;
  for (const Expression& term : terms) {
    if (const auto rat = term.try_rational()) {
      coefficient = Rational(coefficient.numerator() * rat->numerator(),
                             coefficient.denominator() * rat->denominator());
    } else {
      non_numeric.push_back(term);
    }
  }
  std::vector<Expression> out;
  if (coefficient != Rational(1)) {
    out.push_back(rational(coefficient.numerator(), coefficient.denominator()));
  }
  out.insert(out.end(), non_numeric.begin(), non_numeric.end());
  if (out.size() == 1u) return out.front();
  return make_mul(out);
}

Expression distribute_add(const std::vector<PwCase>& cases,
                          const std::vector<Expression>& others) {
  std::vector<PwCase> out;
  for (const PwCase& c : cases)
    out.push_back(PwCase{c.has_condition, c.condition, apply_others(others, c.value, false)});
  return rebuild_piecewise(out);
}

Expression distribute_mul(const std::vector<PwCase>& cases,
                          const std::vector<Expression>& others) {
  std::vector<PwCase> out;
  for (const PwCase& c : cases)
    out.push_back(PwCase{c.has_condition, c.condition, apply_others(others, c.value, true)});
  return rebuild_piecewise(out);
}

// Produto cartesiano de dois Piecewise: condicoes combinam com cond_and;
// caso sem condicao (`otherwise`) combina com o outro caso mantendo a condicao.
std::vector<PwCase> combine_piecewise(const std::vector<PwCase>& left,
                                      const std::vector<PwCase>& right) {
  std::vector<PwCase> out;
  for (const PwCase& a : left) {
    for (const PwCase& b : right) {
      PwCase merged;
      merged.has_condition = a.has_condition || b.has_condition;
      merged.condition = a.has_condition && b.has_condition
                             ? cond_and({a.condition, b.condition})
                             : (a.has_condition ? a.condition : b.condition);
      merged.value = mul({a.value, b.value});
      out.push_back(std::move(merged));
    }
  }
  return out;
}

Expression piecewise_expand_node(const Expression& expression) {
  if (expression.is_null()) return expression;
  switch (expression.type()) {
    case NodeType::Piecewise: {
      std::vector<Expression> expanded;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
        expanded.push_back(piecewise_expand_node(ast_arg_at(expression, i)));
      // Reconstroi sobre os args ja expandidos, preservando pares/otherwise.
      std::vector<Expression> pairs;
      Expression otherwise;
      const std::size_t pair_count = expanded.size() % 2u == 1u ? expanded.size() - 1u : expanded.size();
      for (std::size_t i = 0; i < pair_count; i += 2u) {
        pairs.push_back(expanded[i]);
        pairs.push_back(expanded[i + 1u]);
      }
      if (expanded.size() % 2u == 1u) otherwise = expanded.back();
      return piecewise(pairs, otherwise);
    }
    case NodeType::Add: {
      std::vector<Expression> children;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
        children.push_back(piecewise_expand_node(ast_arg_at(expression, i)));
      // Distribui UM Piecewise por vez ate nao restar nenhum no topo.
      while (true) {
        std::size_t hit = children.size();
        for (std::size_t i = 0; i < children.size(); ++i) {
          if (is_piecewise(children[i])) { hit = i; break; }
        }
        if (hit == children.size()) break;
        std::vector<PwCase> cases;
        if (!split_piecewise(children[hit], &cases)) break;
        std::vector<Expression> others;
        for (std::size_t i = 0; i < children.size(); ++i)
          if (i != hit) others.push_back(children[i]);
        return distribute_add(cases, others);
      }
      return children.size() == 1u ? children.front() : make_add(children);
    }
    case NodeType::Mul: {
      std::vector<Expression> children;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
        children.push_back(piecewise_expand_node(ast_arg_at(expression, i)));
      std::vector<PwCase> acc;
      std::vector<Expression> others;
      bool have_piecewise = false;
      for (const Expression& child : children) {
        std::vector<PwCase> cases;
        if (split_piecewise(child, &cases)) {
          acc = have_piecewise ? combine_piecewise(acc, cases) : cases;
          have_piecewise = true;
        } else {
          others.push_back(child);
        }
      }
      if (have_piecewise) return distribute_mul(acc, others);
      return children.size() == 1u ? children.front() : make_mul(children);
    }
    case NodeType::Pow: {
      if (ast_arg_count(expression) != 2u) return expression;
      const Expression base = piecewise_expand_node(ast_arg_at(expression, 0));
      const Expression exponent = piecewise_expand_node(ast_arg_at(expression, 1));
      std::vector<PwCase> cases;
      const auto exp_value = exponent.try_rational();
      if (is_piecewise(base) && split_piecewise(base, &cases) && exp_value.has_value() &&
          exp_value->is_integer() && exp_value->numerator().to_long_long() >= 0) {
        std::vector<PwCase> out;
        for (const PwCase& c : cases) {
          Expression mapped;
          const auto inner = c.value.type() == NodeType::Pow && ast_arg_count(c.value) == 2u
                                 ? ast_arg_at(c.value, 1).try_rational()
                                 : std::nullopt;
          if (inner.has_value() && inner->is_integer()) {
            // (v^m)^n -> v^(m*n) com expoentes inteiros literais.
            const Rational combined(inner->numerator() * exp_value->numerator(),
                                    inner->denominator() * exp_value->denominator());
            mapped = pow(ast_arg_at(c.value, 0),
                         rational(combined.numerator(), combined.denominator()));
          } else if (c.value.try_rational().has_value()) {
            mapped = expand(pow(c.value, exponent));  // dobra constante: 0^2 -> 0
          } else {
            mapped = pow(c.value, exponent);
          }
          out.push_back(PwCase{c.has_condition, c.condition, std::move(mapped)});
        }
        return rebuild_piecewise(out);
      }
      return pow(base, exponent);
    }
    default: {
      std::vector<Expression> children;
      bool changed = false;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
        const Expression arg = ast_arg_at(expression, i);
        Expression next = piecewise_expand_node(arg);
        changed = changed || next != arg;
        children.push_back(std::move(next));
      }
      return changed ? Expression(rebuild_node(expression, children, "piecewise_expand"))
                     : expression;
    }
  }
}

}  // namespace

Expression piecewise_expand(const Expression& expression) {
  if (expression.is_null()) return expression;
  return piecewise_expand_node(expression);
}

}  // namespace symmath