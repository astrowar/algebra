// diff_detail.cpp — regras de derivacao REAL (ver diff_detail.hpp). Aritmetica de coeficientes
// vem da camada canonica compartilhada (internal/poly_canon); nada de segunda verdade numerica.
#include "calculus/diff_detail.hpp"

#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"

namespace symmath {

namespace {

struct Ctx {
  const Expression* var;
  const Assumptions* hyp;
};

bool same_var(const Expression& a, const Expression& b) { return expr_equal(a, b); }

Rational one_rational() { return Rational(1); }

Rational rational_minus_one(Rational r) {
  // r - 1 exato via aritmetica canonica compartilhada.
  return canon_rat_add(r, canon_rat_neg(one_rational()));
}

// Limpeza DETERMINISTA e obvia: remove termos nulos em somas, fatores 0/1 em produtos e
// potencias de expoente 0/1. NAO reordena nem expande — forma canônica fica com expand().
// A reconstrucao preserva o ESCALAR do no (fn/fn_identity/symbol_id/extended): rebuild()
// publica copia apenas operandos, e sem isso sin(x) perderia o proprio FnKind.
bool is_rational_value(const Expression& expression, int value) {
  return expression.type() == NodeType::Rational &&
         expression.rational_value() == Rational(value);
}

// Colapsos OBVIOS de soma/produto (identidades aritmeticas, sem reordenar).
Expression collapse_add(std::vector<Expression> terms) {
  std::vector<Expression> kept;
  for (const Expression& term : terms)
    if (!is_rational_value(term, 0)) kept.push_back(term);
  if (kept.empty()) return number(0);
  if (kept.size() == 1) return kept[0];
  return make_add(kept);
}

Expression collapse_mul(std::vector<Expression> factors) {
  for (const Expression& factor : factors)
    if (is_rational_value(factor, 0)) return number(0);
  std::vector<Expression> kept;
  for (const Expression& factor : factors)
    if (!is_rational_value(factor, 1)) kept.push_back(factor);
  if (kept.empty()) return number(1);
  if (kept.size() == 1) return kept[0];
  return make_mul(kept);
}

Expression tidy(const Expression& expression) {
  std::vector<Expression> kids;
  bool changed = false;
  for (const Expression& kid : expression.args()) {
    const Expression cleaned = tidy(kid);
    changed = changed || !(cleaned == kid);
    kids.push_back(cleaned);
  }
  const bool container = expression.type() == NodeType::Add ||
                         expression.type() == NodeType::Mul ||
                         expression.type() == NodeType::Pow;
  if (!changed && !container) return expression;   // payloads intocados
  if (expression.type() == NodeType::Add) return collapse_add(kids);
  if (expression.type() == NodeType::Mul) return collapse_mul(kids);
  if (expression.type() == NodeType::Pow && kids.size() == 2) {
    if (is_rational_value(kids[1], 0)) return number(1);
    if (is_rational_value(kids[1], 1)) return kids[0];
  }
  if (kids.empty()) return expression;
  return Expression(rebuild_node(expression, kids, "diff_tidy"));
}

std::optional<Expression> diff_child(const Ctx& ctx, const Expression& inner) {
  auto result = diff_core(inner, *ctx.var, *ctx.hyp);
  if (!result) return std::nullopt;
  return tidy(*result);
}

// Soma de contributos ja calculados: descarta nulos e colapsa identidades obvias.
std::optional<Expression> sum_terms(std::vector<Expression> terms) {
  std::vector<Expression> kept;
  for (Expression& term : terms) {
    auto cleaned = tidy(term);
    if (cleaned.type() != NodeType::Rational || !cleaned.rational_value().is_zero())
      kept.push_back(cleaned);
  }
  if (kept.empty()) return number(0);
  if (kept.size() == 1) return kept[0];
  return make_add(kept);
}

std::optional<Expression> diff_sum(const std::vector<Expression>& terms, const Ctx& ctx) {
  std::vector<Expression> contributions;
  for (const Expression& term : terms) {
    auto derivative = diff_child(ctx, term);
    if (!derivative) return std::nullopt;   // cadeia sobre forma desconhecida: ausencia
    contributions.push_back(*derivative);
  }
  return sum_terms(contributions);
}

// Regra do produto n-aria: soma dos produtos em que o i-esimo fator e derivado.
std::optional<Expression> diff_product(const std::vector<Expression>& factors, const Ctx& ctx) {
  for (const Expression& factor : factors)
    if (factor.type() == NodeType::Rational && factor.rational_value().is_zero())
      return number(0);
  std::vector<Expression> contributions;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    auto derivative = diff_child(ctx, factors[i]);
    if (!derivative) return std::nullopt;
    std::vector<Expression> term = factors;
    term[i] = *derivative;
    contributions.push_back(make_mul(term));
  }
  return sum_terms(contributions);
}

// Potencia: expoente RACIONAL usa a regra geral (inteiro cai no mesmo caminho); expoente
// simbolico usa a forma logaritmica u^v * (v' ln u + v u'/u), que cobre x^x e afins.
std::optional<Expression> diff_power(const Expression& base, const Expression& exponent,
                                     const Ctx& ctx) {
  auto inner = diff_child(ctx, base);
  if (!inner) return std::nullopt;
  const auto exp_value = exponent.try_rational();
  if (!exp_value) {
    auto outer = diff_child(ctx, exponent);
    if (!outer) return std::nullopt;
    const auto general = make_add({make_mul({*outer, log(base)}),
                                   make_mul({exponent, *inner, pow(base, number(-1))})});
    return tidy(make_mul({make_pow(base, exponent), general}));
  }
  if (exp_value->is_zero()) return number(0);
  const auto shifted = rational_minus_one(*exp_value);
  return tidy(make_mul({canon_rat_expr(*exp_value), make_pow(base, canon_rat_expr(shifted)), *inner}));
}

Expression square_of(const Expression& u) { return make_pow(u, number(2)); }
Expression one_minus(const Expression& u) {
  return make_add({number(1), make_mul({number(-1), square_of(u)})});
}
Expression negated(const Expression& expression) { return make_mul({number(-1), expression}); }
Expression inv_sqrt(const Expression& u) { return pow(sqrt(one_minus(u)), number(-1)); }
Expression reciprocal_of(const Expression& expression) { return pow(expression, number(-1)); }

// |x|: derivavel apenas com hipotese declarada. nonzero -> sign(x); positive -> 1.
// Sem hipotese a derivacao e AUSENTE (palpite proibido pela politica de falhas).
std::optional<Expression> diff_abs(const Expression& u, const Ctx& ctx) {
  if (!same_var(u, *ctx.var)) return std::nullopt;
  if (ctx.hyp->has_nonzero(*ctx.var)) return make_fn(FnKind::Sign, {u});
  if (ctx.hyp->has_positive(*ctx.var)) return number(1);
  return std::nullopt;
}

// Trig diretas/inversas, hiperbolicas, exp e log por regra da cadeia; demais FnKind
// (gamma/erf/floor/sign/custom/relacionais) estao FORA das regras: ausencia honesta.
std::optional<Expression> diff_fn(const Expression& expression, const Ctx& ctx) {
  if (!expression.node()->fn_identity.empty()) return std::nullopt;
  const auto args = expression.args();
  if (args.size() != 1) return std::nullopt;
  const Expression& u = args[0];
  const auto inner = diff_child(ctx, u);
  if (!inner) return std::nullopt;
  std::optional<Expression> result;
  switch (expression.fn_kind()) {
    case FnKind::Sin:    result = mul({cos(u), *inner}); break;
    case FnKind::Cos:    result = negated(mul({sin(u), *inner})); break;
    case FnKind::Tan:    result = mul({*inner, pow(cos(u), number(-2))}); break;
    case FnKind::ArcSin: result = mul({*inner, inv_sqrt(u)}); break;
    case FnKind::ArcCos: result = negated(mul({*inner, inv_sqrt(u)})); break;
    case FnKind::ArcTan: result = mul({*inner, reciprocal_of(add({number(1), square_of(u)}))}); break;
    case FnKind::Sinh:   result = mul({make_fn(FnKind::Cosh, {u}), *inner}); break;
    case FnKind::Cosh:   result = mul({make_fn(FnKind::Sinh, {u}), *inner}); break;
    case FnKind::Tanh:   result = mul({*inner, pow(make_fn(FnKind::Cosh, {u}), number(-2))}); break;
    case FnKind::Exp:    result = mul({exp(u), *inner}); break;
    case FnKind::Log:    result = mul({*inner, reciprocal_of(u)}); break;
    case FnKind::Abs:    return diff_abs(u, ctx);
    default:             return std::nullopt;
  }
  if (!result) return std::nullopt;
  return tidy(*result);
}

}  // namespace

std::optional<Expression> diff_core(const Expression& expression, const Expression& variable,
                                    const Assumptions& assumptions) {
  if (expression.is_null() || variable.is_null()) return std::nullopt;
  const Ctx ctx{&variable, &assumptions};
  switch (expression.type()) {
    case NodeType::Rational:
    case NodeType::Constant:   // pi, e, i: constantes derivam zero
      return number(0);
    case NodeType::Symbol:
      return same_var(expression, variable) ? number(1) : number(0);
    case NodeType::Add:
      return diff_sum(expression.args(), ctx);
    case NodeType::Mul:
      return diff_product(expression.args(), ctx);
    case NodeType::Pow: {
      const auto operands = expression.args();
      if (operands.size() != 2) return std::nullopt;
      return diff_power(operands[0], operands[1], ctx);
    }
    case NodeType::Fn:
      return diff_fn(expression, ctx);
    default:
      return std::nullopt;   // Numeric/Lambda/Apply/Hold/Piecewise/...: ausencia honesta
  }
}

}  // namespace symmath
