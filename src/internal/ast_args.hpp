// ast_args.hpp — private read-only access to AST operands without rebuilding a vector.
//
// PRIVATE INTERNAL HEADER (src/internal): not part of the public API. `Expression::args()` builds
// an independent owning vector of child handles on every call; arithmetic-heavy modules call it
// hundreds of times for a single arity test or one child. These helpers read the node's operand
// list directly and avoid that construction.
//
// Contract:
//   * a null Expression has zero arguments; arg_at yields a null Expression;
//   * out-of-range indices yield a null Expression (absence, never a guess); callers still check
//     arity first, exactly as they checked the size of the previous temporary vector;
//   * an operand returned by ast_arg_at shares ownership of its parent node through the returned
//     Expression handle, so it stays alive independently of the receiver;
//   * operand storage is never reinterpreted as another node type; ast_args only ever reads the
//     NodePtr operands already stored in Node::args.
//
// Mutable copies keep using Expression::args().
#pragma once

#include <cstddef>
#include <optional>

#include "symmath/core/constants.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

// Number of direct operands; 0 for a null Expression.
inline std::size_t ast_arg_count(const Expression& expression) {
  const NodePtr& node = expression.node();
  return node ? node->args.size() : 0;
}

// Direct operand at `index`; null when the receiver or the index is absent.
inline Expression ast_arg_at(const Expression& expression, std::size_t index) {
  const NodePtr& node = expression.node();
  if (!node || index >= node->args.size()) return Expression();
  return Expression(node->args[index]);
}

// Literal numérico inteiro: igualdade estrutural contra number(value).
// Antes vivia como cópia idêntica em cinco TUs de internal/ (conditional_rules,
// exp_rules, special_values, square_collapse, trig_identities).
inline bool is_number(const Expression& expr, long long value) {
  return expr_equal(expr, number(value));
}

// Negação estrutural (-1·expr): atalho sobre o operador unário único de Expression.
// Antes vivia como cópia idêntica em conditional_rules/square_collapse/trig_identities.
inline Expression negated(const Expression& expr) { return -expr; }

// Termo REAL FINITO fechado: Rational, π/e, ou Add/Mul/Pow (expoente racional ≥ 0)
// deles. ±∞ + termo finito real = ±∞ nos reais estendidos — o fold de Add usa isto.
// I, Fn, símbolos, potências de expoente negativo (1/0, 1/x), 0^0 e estendidos NÃO
// são finitos: recusam. Única definição para fold_sum (arith_fold) e candidate_impl.
inline bool is_finite_real_term(const Expression& expr) {
  if (expr.try_rational()) return true;
  if (expr.type() == NodeType::Constant)
    return is_constant_named(expr, "pi") || is_constant_named(expr, "e");
  if (expr.type() == NodeType::Add || expr.type() == NodeType::Mul) {
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
      if (!is_finite_real_term(ast_arg_at(expr, i))) return false;
    return true;
  }
  if (expr.type() == NodeType::Pow && ast_arg_count(expr) == 2) {
    const auto exp = ast_arg_at(expr, 1).try_rational();
    if (!exp || exp->sign() < 0) return false;
    const Expression base = ast_arg_at(expr, 0);
    if (const auto b = base.try_rational()) {
      if (exp->is_integer()) return !exp->is_zero() || !b->is_zero();  // 0^0 indeterminado
      return !b->is_negative();   // expoente fracionario exige base >= 0 (senão é imaginario)
    }
    if (is_constant_named(base, "pi") || is_constant_named(base, "e")) return true;  // > 0
    if (exp->is_zero()) return false;   // base não-literal ^0: conservador
    return is_finite_real_term(base);
  }
  return false;
}

// Sinal (-1, 0 ou +1) de um termo finito real (nullopt se indeterminável, ex.: Add).
// Pré-condição: is_finite_real_term(expr). Dona-única do sinal usado pelo fold ±∞ * termo.
inline std::optional<int> finite_real_sign(const Expression& expr) {
  if (const auto literal = expr.try_rational()) return literal->sign();
  if (expr.type() == NodeType::Constant) return 1;   // pi/e > 0 (is_finite_real_term garantiu)
  if (expr.type() == NodeType::Mul) {
    int sign = 1;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto s = finite_real_sign(ast_arg_at(expr, i));
      if (!s) return std::nullopt;
      if (*s == 0) return 0;
      sign *= *s;
    }
    return sign;
  }
  if (expr.type() == NodeType::Pow && ast_arg_count(expr) == 2) {
    const auto exp = ast_arg_at(expr, 1).try_rational();
    if (!exp) return std::nullopt;
    const Expression base = ast_arg_at(expr, 0);
    if (exp->is_integer()) {
      if (!base.try_rational() && !is_constant_named(base, "pi") && !is_constant_named(base, "e"))
        return std::nullopt;
      const int bs = base.try_rational() ? base.try_rational()->sign() : 1;
      if (bs == 0) return 0;
      if (!exp->numerator().fits_long_long()) return std::nullopt;   // paridade indecidível
      if (exp->numerator().to_long_long() % 2 == 0) return 1;       // par: positivo
      return bs;
    }
    // Expoente fracionario: base >= 0 garantido por is_finite_real_term.
    const auto b = base.try_rational();
    if (b && b->is_zero()) return 0;
    return 1;
  }
  return std::nullopt;   // Add e demais: sinal não decidível localmente
}

// Decisão de infinito em soma de termos JÁ dobrados: ±∞ + só termos finitos reais = ±∞
// (reais estendidos). nullopt = sem infinito, sinal misto (∞ − ∞) ou termo não finito
// (símbolo, Fn, I) — o chamador segue o caminho normal. Bloco ÚNICO compartilhado por
// fold_sum (fold_exact) e candidate_impl (simplify): a decisão de sinal vivia duplicada.
inline std::optional<Expression> extended_sum_value(const std::vector<Expression>& terms) {
  bool has_pos = false, has_neg = false;
  for (const Expression& term : terms) {
    if (is_extended(term)) {
      if (extended_kind_of(term) == ExtendedKind::NegInfinity) has_neg = true;
      else has_pos = true;
      continue;
    }
    if (!is_finite_real_term(term)) return std::nullopt;
  }
  if (has_pos && !has_neg) return positive_infinity();
  if (has_neg && !has_pos) return negative_infinity();
  return std::nullopt;
}

// Decisão de infinito em produto de fatores JÁ dobrados: c · (±∞)^k com c finito real
// não-nulo = ±∞ pelo produto dos sinais (paridade dos −∞ × sinal de c). nullopt = sem
// infinito, fator 0 (0·∞ indeterminado), fator não finito ou sinal indecidível.
// Bloco ÚNICO compartilhado por fold_product (fold_exact) e candidate_impl (simplify).
inline std::optional<Expression> extended_product_value(const std::vector<Expression>& factors) {
  int finite_sign = 1;
  int negative_infinities = 0;
  bool saw_infinity = false;
  for (const Expression& factor : factors) {
    if (is_extended(factor)) {
      saw_infinity = true;
      if (extended_kind_of(factor) == ExtendedKind::NegInfinity) ++negative_infinities;
      continue;
    }
    const auto s = is_finite_real_term(factor) ? finite_real_sign(factor) : std::nullopt;
    if (!s || *s == 0) return std::nullopt;
    finite_sign *= *s;
  }
  if (!saw_infinity) return std::nullopt;
  const bool negative = finite_sign < 0 != (negative_infinities % 2 == 1);
  return negative ? negative_infinity() : positive_infinity();
}

// Varreduras estruturais sobre a AST (única recursão de "ocorrência"): antes viviam como
// 11+ cópias com nomes distintos (mentions/mentions_index/mentions_unknown/occurs/...),
// diferindo só no teste de folha. Três políticas, uma por função:
//   * mentions: folha casa por IGUALDADE ESTRUTURAL contra o alvo (qualquer nó);
//   * mentions_symbol: folha casa só em nós Symbol, por identidade (Constant NÃO casa);
//   * has_free_symbol: qualquer nó Symbol, sem alvo.
// Nenhuma das três trata null de forma especial: ast_arg_count(null)==0 e os testes de
// folha falham naturalmente (mentions(null, null) casa por igualdade estrutural, como as
// cópias anteriores). ode_special::mentions_identity é exceção deliberada (casa também
// Constant via try_symbol_identity) e permanece local.
inline bool mentions(const Expression& expr, const Expression& needle) {
  if (expr_equal(expr, needle)) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (mentions(ast_arg_at(expr, i), needle)) return true;
  return false;
}
inline bool mentions_symbol(const Expression& expr, const Expression& symbol) {
  if (expr.type() == NodeType::Symbol) return expr.symbol_identity() == symbol.symbol_identity();
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (mentions_symbol(ast_arg_at(expr, i), symbol)) return true;
  return false;
}
inline bool has_free_symbol(const Expression& expr) {
  if (expr.type() == NodeType::Symbol) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (has_free_symbol(ast_arg_at(expr, i))) return true;
  return false;
}

// Algum nó Fn em qualquer profundidade (antes: cópias idênticas has_fn_node em
// structural.cpp e contains_fn_node em simplify.cpp).
inline bool has_fn_node(const Expression& expr) {
  if (expr.type() == NodeType::Fn) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (has_fn_node(ast_arg_at(expr, i))) return true;
  return false;
}

// Algum resíduo O(...) (FnKind::BigO) em qualquer profundidade (antes: cópias
// idênticas contains_residual em arith_fold.cpp e has_residual_term em series.cpp;
// a face pública has_residual_term delega para cá).
inline bool contains_residual(const Expression& expr) {
  if (expr.is_null()) return false;
  if (expr.type() == NodeType::Fn && expr.fn_kind() == FnKind::BigO) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (contains_residual(ast_arg_at(expr, i))) return true;
  return false;
}

}  // namespace symmath