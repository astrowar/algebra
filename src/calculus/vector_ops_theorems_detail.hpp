// vector_ops_theorems_detail.hpp — helpers compartilhados entre as fatias de
// teoremas (vector_ops_theorems_*.cpp): tipos de coeficientes e os helpers
// afins/quadraticos usados por mais de uma familia. Definicoes em
// vector_ops_theorems_common.cpp. Sem dependencia de fatia especifica.
#pragma once

#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/core/interval.hpp"
#include "symmath/linalg/matrix.hpp"
#include "symmath/algebra/structural.hpp"  // Replacement

namespace symmath::vt_detail {

struct AffineCoefficients {
  Rational constant_term;
  Rational x_coefficient;
  Rational y_coefficient;
};

struct AffineCoefficientsN {
  Rational constant_term;
  std::vector<Rational> coefficients;  // um por variavel
};

struct QuadraticCoefficients {
  Rational constant_term;
  Rational x_coefficient;
  Rational y_coefficient;
  Rational xx_coefficient;
  Rational xy_coefficient;
  Rational yy_coefficient;
  bool has_quadratic_term() const {
    return !xx_coefficient.is_zero() || !xy_coefficient.is_zero() || !yy_coefficient.is_zero();
  }
  bool is_zero() const {
    return constant_term.is_zero() && x_coefficient.is_zero() && y_coefficient.is_zero() &&
           xx_coefficient.is_zero() && xy_coefficient.is_zero() && yy_coefficient.is_zero();
  }
};

struct AffineCoefficientsQuad {
  Rational constant_term;
  Rational x_coefficient;
  Rational y_coefficient;
};

using RatPoly = std::vector<Rational>;

struct CubicCoefficients {
  Rational constant_term;
  Rational x_coefficient;
  Rational y_coefficient;
  Rational xx_coefficient;
  Rational xy_coefficient;
  Rational yy_coefficient;
  Rational xxx_coefficient;
  Rational xxy_coefficient;
  Rational xyy_coefficient;
  Rational yyy_coefficient;
  bool has_cubic_term() const {
    return !xxx_coefficient.is_zero() || !xxy_coefficient.is_zero() ||
           !xyy_coefficient.is_zero() || !yyy_coefficient.is_zero();
  }
  bool has_quadratic_term() const {
    return !xx_coefficient.is_zero() || !xy_coefficient.is_zero() || !yy_coefficient.is_zero();
  }
  bool is_zero() const {
    return constant_term.is_zero() && x_coefficient.is_zero() && y_coefficient.is_zero() &&
           xx_coefficient.is_zero() && xy_coefficient.is_zero() && yy_coefficient.is_zero() &&
           xxx_coefficient.is_zero() && xxy_coefficient.is_zero() && xyy_coefficient.is_zero() &&
           yyy_coefficient.is_zero();
  }
};

Expression negated_rational_expr(const Rational& value);


Expression poly_to_expression(const RatPoly& poly, const Expression& var);


Expression rational_expr(const Rational& value);


IntegrationResult line_integral_3d(const Expression& field, const Expression& curve,
                                   const Expression& x, const Expression& y,
                                   const Expression& z, const Expression& parameter,
                                   const Expression& lower, const Expression& upper);


RatPoly poly_add(const RatPoly& a, const RatPoly& b);


RatPoly poly_mul(const RatPoly& a, const RatPoly& b);


RatPoly resultant_y(const QuadraticCoefficients& p, const QuadraticCoefficients& q);


RatPoly trim_poly(RatPoly poly);


Rational affine_at(const AffineCoefficientsQuad& a, const Rational& xv, const Rational& yv);


bool expression_is_zero_proven(const Expression& expr);


bool poly_is_zero(const RatPoly& poly);


bool proven_zero(const Expression& expr, const std::vector<Replacement>& replacements);


bool proven_zero_n(const Expression& expr, const std::vector<Expression>& vars,
                   const Vector& point);


std::optional<AffineCoefficientsN> affine_coefficients_n(
    const Expression& expr, const std::vector<Expression>& vars);


std::optional<Rational> rational_at(const Expression& expr, const Expression& x,
                                    const Expression& y, const Expression& xv,
                                    const Expression& yv);


std::optional<Rational> rational_at_n(const Expression& expr,
                                      const std::vector<Expression>& vars,
                                      const std::vector<Rational>& point);


std::optional<Rational> rational_difference(const Expression& a, const Expression& b);


std::vector<Rational> y_candidates_for_x(const Expression& p_expr, const Expression& q_expr,
                                         const Rational& x0, const Expression& x,
                                         const Expression& y);


}  // namespace symmath::vt_detail
