#pragma once
// gauss_rat.hpp — aritmética de racionais gaussianos (re + im·i) sobre Rational exato.
// Dona ÚNICA da multiplicação/soma em Q(i): complex_rules.cpp (simplify) e os pins
// que dobram coeficientes complexos usam isto em vez de reimplementar (ac − bd, ad + bc).
#include <optional>
#include <utility>

#include "internal/poly_canon.hpp"  // canon_rat_* (aritmética canônica única)
#include "symmath/core/constants.hpp"  // is_constant_named(..., "I")
#include "symmath/core/expression.hpp"

namespace symmath {

using GaussRat = std::pair<Rational, Rational>;  // (re, im)

/**
 * @details Multiplica dois racionais gaussianos em Q(i).
 */
inline GaussRat gauss_mul(const GaussRat& a, const GaussRat& b) {
  return {canon_rat_sub(canon_rat_mul(a.first, b.first), canon_rat_mul(a.second, b.second)),
          canon_rat_add(canon_rat_mul(a.first, b.second), canon_rat_mul(a.second, b.first))};
}

/**
 * @details Soma dois racionais gaussianos componente a componente.
 */
inline GaussRat gauss_add(const GaussRat& a, const GaussRat& b) {
  return {canon_rat_add(a.first, b.first), canon_rat_add(a.second, b.second)};
}

/**
 * @details Escala um racional gaussiano por um racional.
 * @param s Fator de escala.
 */
inline GaussRat gauss_scale(const GaussRat& a, const Rational& s) {
  return {canon_rat_mul(a.first, s), canon_rat_mul(a.second, s)};
}

namespace detail {

/**
 * @details Lê uma expressão como racional gaussiano exato dentro de um limite de profundidade.
 * @return Par gaussiano, ou std::nullopt para qualquer outra forma (símbolo, Fn, potência, ...).
 */
inline std::optional<GaussRat> gauss_of_depth(const Expression& expr, int depth) {
  if (const auto r = expr.try_rational()) return GaussRat{*r, Rational{0}};
  if (is_constant_named(expr, "I")) return GaussRat{Rational{0}, Rational{1}};
  if (expr.type() == identity_of(NumericNodeType::Complex) && expr.args().size() == 2u) {
    const auto re = expr.args()[0].try_rational();
    const auto im = expr.args()[1].try_rational();
    if (re && im) return GaussRat{*re, *im};
  }
  if (depth >= 8 || expr.args().empty()) return std::nullopt;
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::optional<GaussRat> acc;
    for (const Expression& term : expr.args()) {
      const auto part = gauss_of_depth(term, depth + 1);
      if (!part) return std::nullopt;
      acc = acc ? std::optional<GaussRat>{gauss_add(*acc, *part)} : part;
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::optional<GaussRat> acc{GaussRat{Rational{1}, Rational{0}}};
    for (const Expression& factor : expr.args()) {
      const auto part = gauss_of_depth(factor, depth + 1);
      if (!part) return std::nullopt;
      acc = gauss_mul(*acc, *part);
    }
    return acc;
  }
  return std::nullopt;
}

}  // namespace detail

/**
 * @details Lê uma expressão como racional gaussiano exato.
 * @return (v, 0) para um racional literal, (re, im) para um Complex de partes racionais,
 *         (re, im) para Add/Mul de literais gaussianos e a constante I, ou std::nullopt para
 *         qualquer outra forma (símbolo, Fn, potência, ...).
 */
inline std::optional<GaussRat> gauss_of(const Expression& expr) {
  return detail::gauss_of_depth(expr, 0);
}

/**
 * @details Converte um racional gaussiano de volta para a forma expressional.
 * @return Expressão racional quando a parte imaginária é zero; Complex(re, im) caso contrário.
 */
inline Expression gauss_to_expression(const GaussRat& value) {
  return value.second.is_zero() ? canon_rat_expr(value.first)
                                : complex_number(canon_rat_expr(value.first),
                                                 canon_rat_expr(value.second));
}

}  // namespace symmath
