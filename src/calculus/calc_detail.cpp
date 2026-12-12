// calc_detail.cpp — implementação dos helpers privados do módulo calculus-integral-series.
// Ver o header para o contrato; resumo: substituição estrutural, dobra EXATA, verificação por
// derivação pública e leitura de forma afim via poly_canon compartilhado.
#include "calc_detail.hpp"

#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/trap.hpp"

#include <vector>

namespace symmath {
namespace calc_detail {

namespace {

Expression subst_node(const Expression& expr, const Expression& var, const Expression& replacement) {
  if (expr.is_null()) return expr;
  if (expr.type() == NodeType::Symbol) {
    const bool hit = var.type() == NodeType::Symbol &&
                     expr.symbol_identity() == var.symbol_identity();
    return hit ? replacement : expr;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (const auto& arg : expr.args()) {
    const Expression folded = subst_node(arg, var, replacement);
    changed = changed || folded != arg;
    children.push_back(folded);
  }
  return changed ? Expression(rebuild_node(expr, children, "calc_subst")) : expr;
}

// Dobra de uma soma achatada: racionais fundidos exatamente; termos iguais estruturalmente
// deduplicados na ordem de aparição (determinismo sem hash próprio).
Expression fold_sum(std::vector<Expression> terms) {
  Rational sum;
  std::vector<Expression> rest;
  for (Expression& term : terms) {
    const Expression folded = fold_exact(term);
    if (const auto literal = folded.try_rational()) {
      sum = canon_rat_add(sum, *literal);
      continue;
    }
    bool duplicate = false;
    for (const auto& kept : rest)
      duplicate = duplicate || expr_equal(kept, folded);
    if (!duplicate) rest.push_back(folded);
  }
  if (!sum.is_zero()) rest.insert(rest.begin(), canon_rat_expr(sum));
  if (rest.empty()) return number(0);
  return rest.size() == 1 ? rest.front() : make_add(rest);
}

Expression fold_product(std::vector<Expression> factors) {
  Rational product(1);
  std::vector<Expression> rest;
  for (Expression& factor : factors) {
    const Expression folded = fold_exact(factor);
    if (const auto literal = folded.try_rational()) {
      if (literal->is_zero()) return number(0);
      product = canon_rat_mul(product, *literal);
      continue;
    }
    rest.push_back(folded);
  }
  if (!product.is_one()) rest.insert(rest.begin(), canon_rat_expr(product));
  if (rest.empty()) return number(1);
  return rest.size() == 1 ? rest.front() : make_mul(rest);
}

// Potência exata de base racional com expoente INTEIRO limitado (|n| <= 64): fora disso ou em
// raízes não perfeitas a estrutura é preservada — dobrar aqui exigiria aproximação (proibido).
std::optional<Expression> exact_power(const Rational& base, const Rational& exponent) {
  const Integer& power = exponent.numerator();
  if (!(exponent.denominator() == Integer{1}) || !power.fits_long_long()) return std::nullopt;
  const long long n = power.to_long_long();
  if (n > 64 || n < -64) return std::nullopt;
  if (base.is_zero() && n < 0) return std::nullopt;   // 0^-m: fora do domínio, sem palpite
  const unsigned magnitude = n < 0 ? static_cast<unsigned>(-n) : static_cast<unsigned>(n);
  Rational result(base.numerator().pow(magnitude), base.denominator().pow(magnitude));
  if (n < 0) result = Rational(result.denominator(), result.numerator());
  if ((n % 2) != 0 && base.is_negative())
    result = Rational(-result.numerator(), result.denominator());
  return canon_rat_expr(result);
}

Expression fold_pow(const Expression& expr) {
  const auto args = expr.args();
  if (args.size() != 2) return expr;
  const Expression base = fold_exact(args[0]);
  const Expression exponent = fold_exact(args[1]);
  const auto power = exponent.try_rational();
  if (power && power->is_zero()) return number(1);
  if (power && power->is_one()) return base;
  const auto literal_base = base.try_rational();
  if (power && literal_base)
    if (const auto folded = exact_power(*literal_base, *power)) return *folded;
  return make_pow(base, exponent);
}

// Pontos notáveis com valor RACIONAL exato: cos/sinh/cosh/exp em 0, sin/tan/tanh/arc* em 0,
// log em 1. arccos(0) = pi/2 é constante (não racional) e fica de fora — honestidade.
std::optional<Expression> notable_fn_value(FnKind kind, const Expression& arg) {
  const auto point = arg.try_rational();
  if (!point) return std::nullopt;
  if (point->is_zero()) {
    switch (kind) {
      case FnKind::Sin: case FnKind::Tan: case FnKind::Sinh: case FnKind::Tanh:
      case FnKind::ArcSin: case FnKind::ArcTan: case FnKind::Abs: case FnKind::Floor:
        return number(0);
      case FnKind::Cos: case FnKind::Cosh: case FnKind::Exp: return number(1);
      default: return std::nullopt;
    }
  }
  if (kind == FnKind::Log && point->is_one()) return number(0);
  return std::nullopt;
}

Expression fold_fn(const Expression& expr) {
  std::vector<Expression> children;
  for (const auto& arg : expr.args()) children.push_back(fold_exact(arg));
  // Punto notável dispensa comparação com o original: cos(x) substituído por cos(0) já chega
  // dobrável — a regra é sobre o VALOR do argumento, não sobre ter mudado nesta passada.
  if (children.size() == 1)
    if (const auto value = notable_fn_value(expr.fn_kind(), children.front())) return *value;
  bool changed = false;
  for (std::size_t i = 0; i < children.size(); ++i) changed = changed || children[i] != expr.args()[i];
  return changed ? Expression(rebuild_node(expr, children, "calc_subst")) : expr;
}

}  // namespace

bool free_of(const Expression& expr, const Expression& var) {
  if (expr.is_null()) return true;
  const bool var_is_symbol = var.type() == NodeType::Symbol;
  if (expr.type() == NodeType::Symbol)
    return !(var_is_symbol && expr.symbol_identity() == var.symbol_identity());
  for (const auto& arg : expr.args())
    if (!free_of(arg, var)) return false;
  return true;
}

Expression subst_var(const Expression& expr, const Expression& var, const Expression& replacement) {
  return subst_node(expr, var, replacement);
}

Expression fold_exact(const Expression& expr) {
  if (expr.is_null()) return expr;
  switch (expr.type()) {
    case NodeType::Add: {
      std::vector<Expression> flat;
      canon_flatten(expr, NodeType::Add, flat);
      return fold_sum(flat);
    }
    case NodeType::Mul: {
      std::vector<Expression> flat;
      canon_flatten(expr, NodeType::Mul, flat);
      return fold_product(flat);
    }
    case NodeType::Pow: return fold_pow(expr);
    case NodeType::Fn: return fold_fn(expr);
    default: return expr;   // folhas e formas fora da aritmética: intactas (ausência honesta)
  }
}

Expression eval_at(const Expression& expr, const Expression& var, const Expression& point) {
  return fold_exact(subst_var(expr, var, point));
}

Expression scale_by(const Expression& coeff, const Expression& body) {
  if (coeff.is_null() || body.is_null()) reject("calc_detail: escala com operando nulo");
  if (body.type() == NodeType::Rational)
    return canon_rat_expr(canon_rat_mul(coeff.rational_value(), body.rational_value()));
  return fold_exact(make_mul({coeff, body}));
}

bool confirms_antiderivative(const Expression& integrand, const Expression& primitive,
                             const Expression& var) {
  if (integrand.is_null() || primitive.is_null()) return false;
  const Expression derived = differentiate(primitive, var);
  if (derived.is_null()) return false;
  // Dobra os DOIS lados após expand: funde associações e números exatos, tornando
  // identidades com divisão (f'/f, potências racionais) prováveis por igualdade
  // estrutural sem segundo normalizador — fold/poly_canon são a camada compartilhada.
  const Expression left = fold_exact(expand(derived));
  const Expression right = fold_exact(expand(integrand));
  if (expr_equal(left, right)) return true;
  return equivalent(left, right);
}

std::optional<AffineShape> affine_shape(const Expression& expr, const Expression& var) {
  CanonBudget budget{512};
  const auto key = canon_atom_key(var, budget);
  if (!key) return std::nullopt;
  const auto poly = canon_polynomial(expr, Assumptions{}, budget);
  if (!poly) return std::nullopt;
  AffineShape shape{Rational{}, Expression()};
  Rational intercept;
  bool seen_slope = false;
  for (const auto& entry : *poly) {
    int degree = 0;
    for (const auto& atom : entry.first) {
      if (atom.first != *key) return std::nullopt;         // átomo estranho: não é afim em x
      if (atom.second > 1) return std::nullopt;            // grau >= 2: não é afim
      degree = atom.second;
    }
    if (degree == 1) {
      if (seen_slope) return std::nullopt;                 // dois termos lineares: inconsistente
      seen_slope = true;
      shape.slope = entry.second;
    } else {
      intercept = canon_rat_add(intercept, entry.second);
    }
  }
  if (!seen_slope || shape.slope.is_zero()) return std::nullopt;
  shape.intercept = canon_rat_expr(intercept);
  return shape;
}

}  // namespace calc_detail
}  // namespace symmath