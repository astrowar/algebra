// assumptions_sos.cpp — fatia SOS de assumptions.cpp: is_square_term,
// is_sos_nonnegative, gram_sos_nonnegative_impl e o wrapper memoizado
// gram_sos_nonnegative. Autocontida; prove()/has_* ficam em assumptions.cpp.
// ESQUELETO: hipoteses sao comparadas por igualdade estrutural. A impressao vive
// no formatador (core/format.hpp), nunca aqui.
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"   // canon_rat_* — unica aritmetica racional canonica
#include "internal/unreachable.hpp"
#include "symmath/core/assumptions.hpp"
#include "core/assumptions_detail.hpp"
#include "symmath/core/constants.hpp"

#include "symmath/algebra/expand.hpp"  // completing-the-square: expand (x+y)^2 etc. before parsing

#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <vector>

namespace symmath {


// --- SOS (sum of squares) certificate helpers [L-INEQ residual] ---------------------
// A square term is: a Pow with a positive even integer exponent (any base,
// including a polynomial base such as (x+y)^2), a Mul with a positive rational
// coefficient whose non-rational factors pair up identically (x*x, (x+y)*(x+y),
// 2*x^2), or a single square factor scaled by a positive rational. An SOS
// expression is a rational constant >= 0, one square term, or an Add whose
// every term is SOS. A negative coefficient or an unpaired factor refuses:
// x^2-y^2 is NOT SOS (the -y^2 term is a negative square).
bool is_square_term(const Expression& term) {
  if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
    const auto e = ast_arg_at(term, 1).try_rational();
    if (e && e->is_integer() && e->numerator().fits_long_long()) {
      const long long n = e->numerator().to_long_long();
      return n > 0 && n % 2 == 0;
    }
    return false;
  }
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return false;
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  Rational coeff(1);
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) coeff = canon_rat_mul(coeff, *literal);
    else rest.push_back(factor);
  }
  if (coeff.sign() <= 0 || rest.empty()) return false;
  if (rest.size() == 1u) return is_square_term(rest.front());
  // Remaining factors must pair up identically: each factor occurs an even
  // number of times (x*x, (x+y)*(x+y), x*x*y*y).
  std::vector<Expression> unmatched;
  for (const Expression& factor : rest) {
    bool paired = false;
    for (std::size_t i = 0; i < unmatched.size(); ++i) {
      if (expr_equal(unmatched[i], factor)) { unmatched.erase(unmatched.begin() + static_cast<long>(i)); paired = true; break; }
    }
    if (!paired) unmatched.push_back(factor);
  }
  return unmatched.empty();
}

bool is_sos_nonnegative(const Expression& expr) {
  if (const auto literal = expr.try_rational()) return !literal->is_negative();
  if (is_square_term(expr)) return true;
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
    if (terms.empty()) return false;
    for (const Expression& term : terms) if (!is_sos_nonnegative(term)) return false;
    return true;
  }
  return false;
}

// --- Completing-the-square for univariate / bivariate quadratics [L-INEQ residual] ---
// is_sos_nonnegative above is syntactic: x^2+2*x*y+y^2+1 is NOT an Add of
// square terms. A quadratic a*x^2+b*x*y+c*y^2+d*x+e*y+f is recognised by
// sequential completion: pivot on x (when a>0) to a*(x+(b*y+d)/2a)^2 plus a
// quadratic in y alone, then complete that too. The final remainder is
// rational and exact: >0 => the form is a sum of squares plus a positive
// constant (Positive), >=0 => NonNegative. A negative Schur complement or
// remainder, a zero pivot with a surviving linear term, or a non-quadratic /
// >2-variable form returns None (conservative Unknown upstream, never a
// guessed sign). The symmetric y-pivot is used when a==0 and c>0.
QuadCompletion quad_completion(const Expression& expr) {
  const Expression expanded = expand(expr);
  if (expanded.is_null()) return QuadCompletion::None;
  struct QuadCoeffs {
    std::vector<Expression> symbols;  // at most 2, in first-seen order
    Rational a{Rational{0}};  // x^2
    Rational b{Rational{0}};  // x*y
    Rational c{Rational{0}};  // y^2
    Rational d{Rational{0}};  // x
    Rational e{Rational{0}};  // y
    Rational f{Rational{0}};  // constant
    std::optional<std::size_t> register_symbol(const Expression& sym) {
      for (std::size_t i = 0; i < symbols.size(); ++i)
        if (expr_equal(symbols[i], sym)) return i;
      if (symbols.size() >= 2u) return std::nullopt;
      symbols.push_back(sym);
      return symbols.size() - 1;
    }
  };
  QuadCoeffs qc;
  std::function<bool(const Expression&)> parse_term = [&](const Expression& term) -> bool {
    if (const auto lit = term.try_rational()) {
      qc.f = canon_rat_add(qc.f, *lit);
      return true;
    }
    if (term.type() == identity_of(AtomicNodeType::Symbol)) {
      const auto idx = qc.register_symbol(term);
      if (!idx) return false;
      if (*idx == 0u) qc.d = canon_rat_add(qc.d, Rational{1});
      else qc.e = canon_rat_add(qc.e, Rational{1});
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(term); ++i)
        if (!parse_term(ast_arg_at(term, i))) return false;
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
      const auto exp = ast_arg_at(term, 1).try_rational();
      const Expression base = ast_arg_at(term, 0);
      if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long() ||
          base.type() != identity_of(AtomicNodeType::Symbol)) return false;
      const long long n = exp->numerator().to_long_long();
      const auto idx = qc.register_symbol(base);
      if (!idx) return false;
      if (n == 1) {
        if (*idx == 0u) qc.d = canon_rat_add(qc.d, Rational{1});
        else qc.e = canon_rat_add(qc.e, Rational{1});
      } else if (n == 2) {
        if (*idx == 0u) qc.a = canon_rat_add(qc.a, Rational{1});
        else qc.c = canon_rat_add(qc.c, Rational{1});
      } else return false;
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      Rational coeff{1};
      std::array<long long, 2> exps{0, 0};
      for (const Expression& factor : factors) {
        if (const auto lit = factor.try_rational()) {
          coeff = canon_rat_mul(coeff, *lit);
          continue;
        }
        if (factor.type() == identity_of(AtomicNodeType::Symbol)) {
          const auto idx = qc.register_symbol(factor);
          if (!idx) return false;
          exps[*idx] += 1;
          continue;
        }
        if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
          const auto exp = ast_arg_at(factor, 1).try_rational();
          const Expression base = ast_arg_at(factor, 0);
          if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long() ||
              base.type() != identity_of(AtomicNodeType::Symbol)) return false;
          const auto idx = qc.register_symbol(base);
          if (!idx) return false;
          exps[*idx] += exp->numerator().to_long_long();
          continue;
        }
        return false;
      }
      if (exps[0] > 2 || exps[1] > 2 || exps[0] + exps[1] > 2) return false;
      if (exps[0] == 0 && exps[1] == 0) qc.f = canon_rat_add(qc.f, coeff);
      else if (exps[0] == 1 && exps[1] == 0) qc.d = canon_rat_add(qc.d, coeff);
      else if (exps[0] == 0 && exps[1] == 1) qc.e = canon_rat_add(qc.e, coeff);
      else if (exps[0] == 2 && exps[1] == 0) qc.a = canon_rat_add(qc.a, coeff);
      else if (exps[0] == 0 && exps[1] == 2) qc.c = canon_rat_add(qc.c, coeff);
      else if (exps[0] == 1 && exps[1] == 1) qc.b = canon_rat_add(qc.b, coeff);
      else return false;
      return true;
    }
    return false;
  };
  if (!parse_term(expanded)) return QuadCompletion::None;
  if (qc.symbols.empty())
    return qc.f.sign() > 0 ? QuadCompletion::Positive
                           : (!qc.f.is_negative() ? QuadCompletion::NonNegative : QuadCompletion::None);
  // Helper for the final one-variable completion: given leading coeff L>0,
  // linear coeff M and constant N (already shifted by the first pivot), the
  // remainder after completing L*t^2+M*t+N is N - M^2/(4L).
  auto finish_one_var = [](const Rational& leading, const Rational& linear,
                           const Rational& constant) -> QuadCompletion {
    if (leading.is_zero())
      return (linear.is_zero() && !constant.is_negative())
                 ? (constant.sign() > 0 ? QuadCompletion::Positive : QuadCompletion::NonNegative)
                 : QuadCompletion::None;
    if (leading.sign() < 0) return QuadCompletion::None;  // indefinite / unbounded below
    const Rational four_l = canon_rat_mul(Rational{4}, leading);
    const auto shift = canon_rat_div(canon_rat_mul(linear, linear), four_l);
    if (!shift) return QuadCompletion::None;
    const Rational remainder = canon_rat_sub(constant, *shift);
    return remainder.sign() > 0 ? QuadCompletion::Positive
                                : (!remainder.is_negative() ? QuadCompletion::NonNegative : QuadCompletion::None);
  };
  if (qc.symbols.size() == 1u) {
    if (qc.a.is_zero()) return finish_one_var(Rational{0}, qc.d, qc.f);  // linear only
    if (qc.a.sign() < 0) return QuadCompletion::None;
    return finish_one_var(qc.a, qc.d, qc.f);
  }
  // Bivariate: pivot on x when a>0, else on y when c>0.
  if (qc.a.sign() > 0) {
    const Rational four_a = canon_rat_mul(Rational{4}, qc.a);
    const Rational two_a = canon_rat_mul(Rational{2}, qc.a);
    // c' = c - b^2/(4a) = (4a*c - b^2)/(4a); e' = e - b*d/(2a); f' = f - d^2/(4a)
    const auto c_prime = canon_rat_div(canon_rat_sub(canon_rat_mul(four_a, qc.c), canon_rat_mul(qc.b, qc.b)), four_a);
    const auto be = canon_rat_div(canon_rat_mul(qc.b, qc.d), two_a);
    const auto dd = canon_rat_div(canon_rat_mul(qc.d, qc.d), four_a);
    if (!c_prime || !be || !dd) return QuadCompletion::None;
    const Rational e_prime = canon_rat_sub(qc.e, *be);
    const Rational f_prime = canon_rat_sub(qc.f, *dd);
    return finish_one_var(*c_prime, e_prime, f_prime);
  }
  if (qc.c.sign() > 0) {
    const Rational four_c = canon_rat_mul(Rational{4}, qc.c);
    const Rational two_c = canon_rat_mul(Rational{2}, qc.c);
    // Symmetric y-pivot: a' = a - b^2/(4c); d' = d - b*e/(2c); f' = f - e^2/(4c)
    const auto a_prime = canon_rat_div(canon_rat_sub(canon_rat_mul(four_c, qc.a), canon_rat_mul(qc.b, qc.b)), four_c);
    const auto be = canon_rat_div(canon_rat_mul(qc.b, qc.e), two_c);
    const auto ee = canon_rat_div(canon_rat_mul(qc.e, qc.e), four_c);
    if (!a_prime || !be || !ee) return QuadCompletion::None;
    const Rational d_prime = canon_rat_sub(qc.d, *be);
    const Rational f_prime = canon_rat_sub(qc.f, *ee);
    return finish_one_var(*a_prime, d_prime, f_prime);
  }
  return QuadCompletion::None;  // a,c <= 0: no positive pivot (b*x*y alone is unbounded below)
}

// --- General SOS via the Gram matrix [L-INEQ residual] ---
// Univariate degree <= 12 (basis [1, x, ..., x^m], m = degree/2), bivariate
// total degree <= 4 (basis [1, x, y, x^2, xy, y^2] for degree 4, [1, x, y]
// for degree 2), trivariate total degree <= 4 (basis
// [1, x, y, z, x^2, xy, xz, y^2, yz, z^2] for degree 4, [1, x, y, z] for
// degree 2), quadrivariate total degree <= 4 (basis
// [1, x, y, z, w, x^2, xy, xz, xw, y^2, yz, yw, z^2, zw, w^2] (15) for
// degree 4, [1, x, y, z, w] for degree 2), quinary total degree <= 2
// (basis [1, x, y, z, w, v], degree <= 1, for degree 2 only), senary
// total degree <= 2 (basis [1, x, y, z, w, v, u], degree <= 1, for
// degree 2 only), septenary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t], degree <= 1, for degree 2 only), octonary
// total degree <= 2 (basis [1, x, y, z, w, v, u, t, s],
// degree <= 1, for degree 2 only) and nonary total degree <= 2
// (basis [1, x, y, z, w, v, u, t, s, r], degree <= 1, for
// degree 2 only) and decary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q], degree <= 1, for
// degree 2 only) and undecary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p], degree <= 1, for
// degree 2 only) and duodecary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o], degree <= 1, for
// degree 2 only) and tredecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n], degree <= 1, for
// degree 2 only) and tetradecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m], degree <= 1, for
// degree 2 only) and pentadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l], degree <= 1, for
// degree 2 only) and hexadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k], degree <= 1, for
// degree 2 only) and heptadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j], degree <= 1, for
// degree 2 only) and octodecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i], degree <= 1, for
// degree 2 only) and nonadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h], degree <= 1,
// for degree 2 only) and vicenesimal total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g], degree <= 1,
// for degree 2 only) and unvicenesimal total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f], degree <= 1,
// for degree 2 only) and enneadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e], degree <= 1,
// for degree 2 only) and icosaedric total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d], degree <= 1,
// for degree 2 only) and unicosaedric total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c], degree <= 1,
// for degree 2 only) and vicosaedric total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b], degree <= 1,
// for degree 2 only) and unvicosaedric total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a], degree <= 1,
// for degree 2 only) and 27-variable total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a, z], degree <= 1,
// for degree 2 only) and octavigesimal total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a, z, y2], degree <= 1,
// for degree 2 only; symbols in first-seen order).
// The quinary degree-2 Gram
// has 21 symmetric variables and 21 equations, so its free dimension is
// 0 and no descent is needed; PSD is tested by exact rational symmetric
// elimination (see is_psd_elim below), never by enumerating the
// 2^21-1 principal minors. The senary degree-2 Gram is the same shape
// with 28 symmetric variables and 28 equations (the 21 degree-2
// monomials are row exponents, not basis functions), free dimension 0.
// The septenary degree-2 Gram is the same shape with 36 symmetric
// variables and 36 equations (28 of them degree-2 row monomials),
// free dimension 0, tested by the same O(n^3) elimination PSD test
// and, for Positive, the kernel test -- never by enumerating the
// 2^36-1 principal minors. The octonary degree-2 Gram is the same
// shape with 45 symmetric variables and 45 equations (36 of them
// degree-2 row monomials), Gram 9x9, free dimension 0, tested by
// the same O(n^3) elimination PSD test and, for Positive, the kernel
// test -- never by enumerating the 2^45-1 principal minors. The
// nonary degree-2 Gram is the same shape with 55 symmetric variables
// and 55 equations (45 of them degree-2 row monomials), Gram 10x10,
// free dimension 0, tested by the same O(n^3) elimination PSD test
// and, for Positive, the kernel test -- never by enumerating the
// principal minors. The decary degree-2 Gram is the same shape
// with 66 symmetric variables and 66 equations (55 of them
// degree-2 row monomials), Gram 11x11, free dimension 0, tested
// by the same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors. The
// undecary degree-2 Gram is the same shape with 78 symmetric
// variables and 78 equations (66 of them degree-2 row monomials),
// Gram 12x12, free dimension 0, tested by the same O(n^3)
// elimination PSD test and, for Positive, the kernel test --
// never by enumerating the principal minors. The duodecary
// degree-2 Gram is the same shape with 91 symmetric variables
// and 91 equations (78 of them degree-2 row monomials),
// Gram 13x13, free dimension 0, tested by the same O(n^3)
// elimination PSD test and, for Positive, the kernel test --
// never by enumerating the principal minors. The tredecimary
// degree-2 Gram is the same shape with 105 symmetric variables
// and 105 equations (91 of them degree-2 row monomials),
// Gram 14x14, free dimension 0, tested by the same O(n^3)
// elimination PSD test and, for Positive, the kernel test --
// never by enumerating the principal minors. The tetradecimary
// degree-2 Gram is the same shape with 120 symmetric variables
// and 120 equations (105 of them degree-2 row monomials),
// Gram 15x15, free dimension 0, tested by the same O(n^3)
// elimination PSD test and, for Positive, the kernel test --
// never by enumerating the principal minors. (The basis is
// degree <= 1, h = 1, not the 105 degree-2 monomials: those
// are row exponents of the Gram system, not basis functions.)
// The pentadecimary degree-2 Gram is the same shape with 136
// symmetric variables and 136 equations (120 of them degree-2
// row monomials), Gram 16x16, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 120 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The hexadecimary degree-2 Gram is the same shape with 153
// symmetric variables and 153 equations (136 of them degree-2
// row monomials), Gram 17x17, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 136 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The heptadecimary degree-2 Gram is the same shape with 171
// symmetric variables and 171 equations (153 of them degree-2
// row monomials), Gram 18x18, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 153 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The octodecimary degree-2 Gram is the same shape with 190
// symmetric variables and 190 equations (171 of them degree-2
// row monomials), Gram 19x19, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 171 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The nonadecimary degree-2 Gram is the same shape with 210
// symmetric variables and 210 equations (190 of them degree-2
// row monomials), Gram 20x20, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 190 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The vicenesimal degree-2 Gram is the same shape with 231
// symmetric variables and 231 equations (210 of them degree-2
// row monomials: 20 squares and 190 unit pairs), Gram 21x21,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 210 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The unvicenesimal degree-2 Gram is the same shape with 253
// symmetric variables and 253 equations (231 of them degree-2
// row monomials: 21 squares and 210 unit pairs), Gram 22x22,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 231 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The enneadecimary degree-2 Gram is the same shape with 275
// symmetric variables and 275 equations (253 of them degree-2
// row monomials: 22 squares and 231 unit pairs), Gram 23x23,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 253 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The icosaedric degree-2 Gram is the same shape with 300
// symmetric variables and 300 equations (276 of them degree-2
// row monomials: 23 squares and 253 unit pairs), Gram 24x24,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 276 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The unicosaedric degree-2 Gram is the same shape with 325
// symmetric variables and 325 equations (300 of them degree-2
// row monomials: 24 squares and 276 unit pairs), Gram 25x25,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 300 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The vicosaedric degree-2 Gram is the same shape with 350
// symmetric variables and 350 equations (325 of them degree-2
// row monomials: 25 squares and 300 unit pairs), Gram 26x26,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 325 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The unvicosaedric degree-2 Gram is the same shape with 378
// symmetric variables and 378 equations (351 of them degree-2
// row monomials: 26 squares and 325 unit pairs), Gram 27x27,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 351 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The 27-variable degree-2 Gram is the same shape with 406
// symmetric variables and 406 equations (378 of them degree-2
// row monomials: 27 squares and 351 unit pairs), Gram 28x28,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 378 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The octavigesimal degree-2 Gram is the same shape with 435
// symmetric variables and 435 equations (406 of them degree-2
// row monomials: 28 squares and 378 unit pairs), Gram 29x29,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 406 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// As with the quinary and senary cases, no descent is needed:
// the only candidate is the particular Gram.
// The degree-4 quadrivariate Gram (n=15) cannot
// use all principal minors per evaluation (2^15-1 determinants); PSD there
// is tested by exact rational symmetric elimination, which is equivalent
// to all principal minors >= 0. A polynomial p is a sum of squares
// iff p = v^T Q v for a symmetric PSD Gram matrix Q over the basis v. The
// coefficient equations sum_{i+j=k} Q_ij = c_k (Q_ij counted twice for i != j)
// are linear in Q; they are solved exactly over Q by Gauss-Jordan (particular
// solution + nullspace basis). The remaining freedom is searched over a
// deterministic bounded rational grid, simplest values first (0, +-1, +-1/2,
// ...); a candidate is accepted only when ALL principal minors are >= 0
// (PSD). For Property::Positive the basis starts with 1, so PSD is not
// enough: strict positivity is exactly PSD plus a kernel with no vector
// of nonzero first component (a kernel vector with first component 1
// would be v(x) at a zero of p; conversely v^T Q v = 0 with Q PSD forces
// Qv = 0). A positive-definite Gram satisfies this but is not necessary:
// (x+y+z)^2+1 has the singular PSD Gram diag(1, J_3). Partial assignments prune the search with the
// principal minors of the Q entries already determined by the assigned free
// variables. Principal-minor testing is the exact rational analogue of an
// LDL/Cholesky decomposition: singular PSD Grams (e.g. Q02 = -1/2 for
// x^4 - x^2 + 1) are accepted without square roots. No candidate closing
// returns false (conservative Unknown upstream).
// PSD is tested by exact symmetric elimination in pivot order: a
// positive pivot is eliminated (its Schur complement is PSD iff the
// matrix is), a zero pivot forces a zero row/column, and a negative
// diagonal or a zero pivot with a nonzero row refutes PSD. This is
// equivalent to all principal minors >= 0, in O(n^3) instead of 2^n.
bool gram_sos_nonnegative_impl(const Expression& expr, bool require_positive_definite) {
  const Expression expanded = expand(expr);
  if (expanded.is_null()) return false;
  // Cheap shape gate: prove() reaches this fallback for every subterm,
  // including bare symbols, rationals and odd powers, where a Gram
  // matrix can never apply (degree < 2, odd, or non-polynomial). Reject
  // before the std::map parse -- these calls dominated the profile
  // (45k univariate calls vs ~900 genuine Gram candidates).
  if (expanded.type() == identity_of(AtomicNodeType::Symbol) ||
      expanded.type() == identity_of(AtomicNodeType::Constant) ||
      expanded.try_rational().has_value())
    return false;
  if (expanded.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expanded) == 2) {
    const auto e = ast_arg_at(expanded, 1).try_rational();
    const Expression base = ast_arg_at(expanded, 0);
    if (!e || !e->is_integer() || !e->numerator().fits_long_long() ||
        base.type() != identity_of(AtomicNodeType::Symbol))
      return false;
    const long long n = e->numerator().to_long_long();
    if (n < 2 || n > 12 || n % 2 != 0) return false;
  } else if (expanded.type() != identity_of(AlgebraicNodeType::Add) &&
             expanded.type() != identity_of(AlgebraicNodeType::Mul) &&
             expanded.type() != identity_of(AlgebraicNodeType::Pow))
    return false;
  std::vector<Expression> symbols;
  std::map<std::array<int, 28>, Rational> coeffs;
  const auto register_symbol = [&](const Expression& sym) -> std::optional<std::size_t> {
    for (std::size_t i = 0; i < symbols.size(); ++i)
      if (expr_equal(symbols[i], sym)) return i;
    if (symbols.size() >= 28u) return std::nullopt;
    symbols.push_back(sym);
    return symbols.size() - 1;
  };
  std::function<bool(const Expression&)> parse_term = [&](const Expression& term) -> bool {
    if (const auto lit = term.try_rational()) {
      coeffs[{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}] = canon_rat_add(coeffs[{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}], *lit);
      return true;
    }
    if (term.type() == identity_of(AtomicNodeType::Symbol)) {
      const auto idx = register_symbol(term);
      if (!idx) return false;
      std::array<int, 28> exps{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
      exps[*idx] = 1;
      coeffs[exps] = canon_rat_add(coeffs[exps], Rational{1});
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(term); ++i) if (!parse_term(ast_arg_at(term, i))) return false;
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
      const auto exp = ast_arg_at(term, 1).try_rational();
      const Expression base = ast_arg_at(term, 0);
      if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long() ||
          base.type() != identity_of(AtomicNodeType::Symbol)) return false;
      const long long n = exp->numerator().to_long_long();
      if (n < 0 || n > 12) return false;
      const auto idx = register_symbol(base);
      if (!idx) return false;
      std::array<int, 28> exps{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
      exps[*idx] = static_cast<int>(n);
      coeffs[exps] = canon_rat_add(coeffs[exps], Rational{1});
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      Rational coeff{1};
      std::array<int, 28> exps{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
      for (const Expression& factor : factors) {
        if (const auto lit = factor.try_rational()) { coeff = canon_rat_mul(coeff, *lit); continue; }
        if (factor.type() == identity_of(AtomicNodeType::Symbol)) {
          const auto idx = register_symbol(factor);
          if (!idx) return false;
          exps[*idx] += 1;
          continue;
        }
        if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
          const auto exp = ast_arg_at(factor, 1).try_rational();
          const Expression base = ast_arg_at(factor, 0);
          if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long() ||
              base.type() != identity_of(AtomicNodeType::Symbol)) return false;
          const long long n = exp->numerator().to_long_long();
          if (n < 0 || n > 12) return false;
          const auto idx = register_symbol(base);
          if (!idx) return false;
          exps[*idx] += static_cast<int>(n);
          continue;
        }
        return false;
      }
      if (exps[0] + exps[1] + exps[2] + exps[3] + exps[4] + exps[5] + exps[6] + exps[7] + exps[8] + exps[9] + exps[10] + exps[11] + exps[12] + exps[13] + exps[14] + exps[15] + exps[16] + exps[17] + exps[18] + exps[19] + exps[20] + exps[21] + exps[22] + exps[23] + exps[24] + exps[25] + exps[26] + exps[27] > 12) return false;
      coeffs[exps] = canon_rat_add(coeffs[exps], coeff);
      return true;
    }
    return false;
  };
  if (!parse_term(expanded) || symbols.empty() || symbols.size() > 28u) return false;
  int degree = -1;
  for (const auto& [exps, coeff] : coeffs)
    if (!coeff.is_zero()) degree = std::max(degree, exps[0] + exps[1] + exps[2] + exps[3] + exps[4] + exps[5] + exps[6] + exps[7] + exps[8] + exps[9] + exps[10] + exps[11] + exps[12] + exps[13] + exps[14] + exps[15] + exps[16] + exps[17] + exps[18] + exps[19] + exps[20] + exps[21] + exps[22] + exps[23] + exps[24] + exps[25] + exps[26] + exps[27]);
  if (degree < 2 || degree % 2 != 0) return false;
  if (symbols.size() == 1u && degree > 12) return false;
  if (symbols.size() >= 2u && symbols.size() <= 4u && degree > 4) return false;  // bivariate, trivariate and quadrivariate: degree <= 4
  if (symbols.size() == 5u && degree > 2) return false;  // quinary: degree <= 2 only (h = 1)
  if (symbols.size() == 6u && degree > 2) return false;  // senary: degree <= 2 only (h = 1)
  if (symbols.size() == 7u && degree > 2) return false;  // septenary: degree <= 2 only (h = 1)
  if (symbols.size() == 8u && degree > 2) return false;  // octonary: degree <= 2 only (h = 1)
  if (symbols.size() == 9u && degree > 2) return false;  // nonary: degree <= 2 only (h = 1)
  if (symbols.size() == 10u && degree > 2) return false;  // decary: degree <= 2 only (h = 1)
  if (symbols.size() == 11u && degree > 2) return false;  // undecary: degree <= 2 only (h = 1)
  if (symbols.size() == 12u && degree > 2) return false;  // duodecary: degree <= 2 only (h = 1)
  if (symbols.size() == 13u && degree > 2) return false;  // tredecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 14u && degree > 2) return false;  // tetradecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 15u && degree > 2) return false;  // pentadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 16u && degree > 2) return false;  // hexadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 17u && degree > 2) return false;  // heptadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 18u && degree > 2) return false;  // octodecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 19u && degree > 2) return false;  // nonadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 20u && degree > 2) return false;  // vicenesimal: degree <= 2 only (h = 1)
  if (symbols.size() == 21u && degree > 2) return false;  // unvicenesimal: degree <= 2 only (h = 1)
  if (symbols.size() == 22u && degree > 2) return false;  // enneadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 23u && degree > 2) return false;  // icosaedric: degree <= 2 only (h = 1)
  if (symbols.size() == 24u && degree > 2) return false;  // unicosaedric: degree <= 2 only (h = 1)
  if (symbols.size() == 25u && degree > 2) return false;  // vicosaedric: degree <= 2 only (h = 1)
  if (symbols.size() == 26u && degree > 2) return false;  // unvicosaedric: degree <= 2 only (h = 1)
  if (symbols.size() == 27u && degree > 2) return false;  // heptavigesimal: degree <= 2 only (h = 1)
  if (symbols.size() == 28u && degree > 2) return false;  // octavigesimal: degree <= 2 only (h = 1)
  if (const auto it = coeffs.find({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}); it != coeffs.end() && it->second.is_negative()) return false;
  if (symbols.size() == 1u) {
    const auto it = coeffs.find({degree, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
    if (it == coeffs.end() || it->second.sign() <= 0) return false;
  }
  const int h = degree / 2;
  std::vector<std::array<int, 28>> basis;
  // Gerador único de vetores de expoente (substitui as cadeias manuais
  // por contagem de símbolos): grau total crescente, expoentes decrescentes
  // por posição — a mesma ordem das cadeias anteriores (n=3, h=2 ->
  // [1, x, y, z, x^2, xy, xz, y^2, yz, z^2]).
  auto append_exponent_vectors = [&](auto&& self, std::vector<std::array<int, 28>>& out,
                                     std::size_t n, int total, std::size_t pos, int remaining,
                                     std::array<int, 28>& cur) -> void {
    if (pos + 1 == n) { cur[pos] = remaining; out.push_back(cur); return; }
    for (int e = remaining; e >= 0; --e) {
      cur[pos] = e;
      self(self, out, n, total, pos + 1, remaining - e, cur);
    }
  };
  auto exponent_vectors = [&](std::size_t n, int max_total) {
    std::vector<std::array<int, 28>> out;
    std::array<int, 28> cur{};
    for (int total = 0; total <= max_total; ++total)
      append_exponent_vectors(append_exponent_vectors, out, n, static_cast<int>(total), 0, total, cur);
    return out;
  };
  basis = exponent_vectors(symbols.size(), h);
  // Row exponents: every sum of two basis exponents, in the same order.
  std::vector<std::array<int, 28>> row_exps;
  const int max_total = 2 * h;
  row_exps = exponent_vectors(symbols.size(), max_total);
  const int n = static_cast<int>(basis.size());
  std::vector<std::pair<int, int>> var_pairs;
  std::vector<std::vector<int>> var_index(static_cast<std::size_t>(n),
                                          std::vector<int>(static_cast<std::size_t>(n), -1));
  for (int i = 0; i < n; ++i) for (int j = i; j < n; ++j) {
    var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = static_cast<int>(var_pairs.size());
    var_pairs.emplace_back(i, j);
  }
  const int nvars = static_cast<int>(var_pairs.size());
  std::vector<Rational> particular(static_cast<std::size_t>(nvars), Rational{0});
  std::vector<int> free_cols;
  // Compact RREF store replacing the dense null_basis (free_cols x nvars
  // Rationals: 288 KB for the quadrivariate degree-4 Gram, alive
  // alongside `aug`). Each pivot row of the RREF system is 1 at its pivot
  // column and nonzero only at free columns, so store ONLY those free
  // entries: pivot_cols.size() x free_cols.size() Rationals. `aug` dies
  // at the end of the else block; descent then works from this store.
  std::vector<int> pivot_cols;
  std::vector<Rational> rref_free;  // row-major: pivot ordinal x free ordinal
  if (h == 1) {
    // Fast path (degree 2): basis is {1} + unit vectors, so each Gram
    // variable Q[i][j] is determined by exactly one coefficient:
    // Q[i][j] = coeff(basis[i] + basis[j]) / (i == j ? 1 : 2).
    // No Gauss-Jordan over the (n(n+1)/2)^2 augmented matrix -- the
    // general path below is O(n^6) rational operations at n=29.
    // free_cols stays empty, so the caller falls through to
    // acceptable(build_matrix(vars_for({}))) exactly as before.
    for (const auto& [i, j] : var_pairs) {
      std::array<int, 28> sum{};
      for (int k = 0; k < 28; ++k)
        sum[static_cast<std::size_t>(k)] = basis[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] +
                                           basis[static_cast<std::size_t>(j)][static_cast<std::size_t>(k)];
      const auto it = coeffs.find(sum);
      if (it == coeffs.end()) continue;  // coefficient 0
      Rational value = it->second;
      if (i != j) {
        const auto halved = canon_rat_div(value, Rational{2});
        if (!halved) return false;
        value = *halved;
      }
      particular[static_cast<std::size_t>(var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)])] = value;
    }
  } else {
    const int nrows = static_cast<int>(row_exps.size());
    const std::size_t aug_width = static_cast<std::size_t>(nvars) + 1;
    // Flat augmented matrix: ONE allocation instead of nrows+1 (row
    // vectors + per-row Rational{0} copies). Peak heap drops by the
    // per-row vector overhead/fragmentation; access via AT(r, c).
    std::vector<Rational> aug(static_cast<std::size_t>(nrows) * aug_width);
    const auto AT = [&](int r, int c) -> Rational& {
      return aug[static_cast<std::size_t>(r) * aug_width + static_cast<std::size_t>(c)];
    };
    const auto ATc = [&](int r, int c) -> const Rational& {
      return aug[static_cast<std::size_t>(r) * aug_width + static_cast<std::size_t>(c)];
    };
    for (int r = 0; r < nrows; ++r) {
      for (const auto& [i, j] : var_pairs) {
        const std::array<int, 28> sum{basis[static_cast<std::size_t>(i)][0] + basis[static_cast<std::size_t>(j)][0],
                                     basis[static_cast<std::size_t>(i)][1] + basis[static_cast<std::size_t>(j)][1],
                                     basis[static_cast<std::size_t>(i)][2] + basis[static_cast<std::size_t>(j)][2],
                                     basis[static_cast<std::size_t>(i)][3] + basis[static_cast<std::size_t>(j)][3],
                                     basis[static_cast<std::size_t>(i)][4] + basis[static_cast<std::size_t>(j)][4],
                                     basis[static_cast<std::size_t>(i)][5] + basis[static_cast<std::size_t>(j)][5],
                                     basis[static_cast<std::size_t>(i)][6] + basis[static_cast<std::size_t>(j)][6],
                                     basis[static_cast<std::size_t>(i)][7] + basis[static_cast<std::size_t>(j)][7],
                                     basis[static_cast<std::size_t>(i)][8] + basis[static_cast<std::size_t>(j)][8],
                                     basis[static_cast<std::size_t>(i)][9] + basis[static_cast<std::size_t>(j)][9],
                                     basis[static_cast<std::size_t>(i)][10] + basis[static_cast<std::size_t>(j)][10],
                                     basis[static_cast<std::size_t>(i)][11] + basis[static_cast<std::size_t>(j)][11],
                                     basis[static_cast<std::size_t>(i)][12] + basis[static_cast<std::size_t>(j)][12],
                                     basis[static_cast<std::size_t>(i)][13] + basis[static_cast<std::size_t>(j)][13],
                                     basis[static_cast<std::size_t>(i)][14] + basis[static_cast<std::size_t>(j)][14],
                                     basis[static_cast<std::size_t>(i)][15] + basis[static_cast<std::size_t>(j)][15],
                                     basis[static_cast<std::size_t>(i)][16] + basis[static_cast<std::size_t>(j)][16],
                                     basis[static_cast<std::size_t>(i)][17] + basis[static_cast<std::size_t>(j)][17],
                                     basis[static_cast<std::size_t>(i)][18] + basis[static_cast<std::size_t>(j)][18],
                                     basis[static_cast<std::size_t>(i)][19] + basis[static_cast<std::size_t>(j)][19],
                                     basis[static_cast<std::size_t>(i)][20] + basis[static_cast<std::size_t>(j)][20],
                                     basis[static_cast<std::size_t>(i)][21] + basis[static_cast<std::size_t>(j)][21],
                                     basis[static_cast<std::size_t>(i)][22] + basis[static_cast<std::size_t>(j)][22],
                                     basis[static_cast<std::size_t>(i)][23] + basis[static_cast<std::size_t>(j)][23],
                                     basis[static_cast<std::size_t>(i)][24] + basis[static_cast<std::size_t>(j)][24],
                                     basis[static_cast<std::size_t>(i)][25] + basis[static_cast<std::size_t>(j)][25],
                                     basis[static_cast<std::size_t>(i)][26] + basis[static_cast<std::size_t>(j)][26],
                                     basis[static_cast<std::size_t>(i)][27] + basis[static_cast<std::size_t>(j)][27]};
        if (sum == row_exps[static_cast<std::size_t>(r)])
          AT(r, var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) = 
              Rational{i == j ? 1 : 2};
      }
      const auto it = coeffs.find(row_exps[static_cast<std::size_t>(r)]);
      if (it != coeffs.end()) AT(r, nvars) = it->second;
    }
    std::vector<int> pivot_row_for_col(static_cast<std::size_t>(nvars), -1);
    int row = 0;
    for (int col = 0; col < nvars && row < nrows; ++col) {
      int pivot = -1;
      for (int r = row; r < nrows; ++r) if (!ATc(r, col).is_zero()) { pivot = r; break; }
      if (pivot < 0) continue;
      for (std::size_t c = 0; c < aug_width; ++c)
        std::swap(AT(row, static_cast<int>(c)), AT(pivot, static_cast<int>(c)));
      const Rational piv = AT(row, col);
      for (int c = col; c <= nvars; ++c) {
        const auto scaled = canon_rat_div(AT(row, c), piv);
        if (!scaled) return false;
        AT(row, c) = *scaled;
      }
      for (int r = 0; r < nrows; ++r) {
        if (r == row || AT(r, col).is_zero()) continue;
        const Rational factor = AT(r, col);
        for (int c = col; c <= nvars; ++c) {
          const Rational sub = canon_rat_mul(factor, AT(row, c));
          AT(r, c) = canon_rat_sub(AT(r, c), sub);
        }
      }
      pivot_row_for_col[static_cast<std::size_t>(col)] = row; ++row;
    }
    for (int r = 0; r < nrows; ++r) {
      bool all_zero = true;
      for (int c = 0; c < nvars; ++c) if (!ATc(r, c).is_zero()) { all_zero = false; break; }
      if (all_zero && !AT(r, nvars).is_zero()) return false;
    }
    for (int col = 0; col < nvars; ++col) {
      if (pivot_row_for_col[static_cast<std::size_t>(col)] >= 0)
        particular[static_cast<std::size_t>(col)] = AT(pivot_row_for_col[static_cast<std::size_t>(col)], nvars);
      else free_cols.push_back(col);
    }
    for (int col = 0; col < nvars; ++col)
      if (pivot_row_for_col[static_cast<std::size_t>(col)] >= 0) pivot_cols.push_back(col);
    // Exact reserve: push_back growth would double past the 70x50 store
    // (6144 slots, 295 KB) and the overshoot would sit next to `aug`.
    rref_free.reserve(pivot_cols.size() * free_cols.size());
    for (int col : pivot_cols)
      for (int f : free_cols) rref_free.push_back(AT(pivot_row_for_col[static_cast<std::size_t>(col)], f));  }
  auto principal_det = [&](const std::vector<std::vector<Rational>>& mat, const std::vector<int>& idx) -> Rational {
    const int k = static_cast<int>(idx.size());
    std::vector<std::vector<Rational>> a(static_cast<std::size_t>(k), std::vector<Rational>(static_cast<std::size_t>(k), Rational{0}));
    for (int r = 0; r < k; ++r) for (int c = 0; c < k; ++c)
      a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = mat[static_cast<std::size_t>(idx[static_cast<std::size_t>(r)])][static_cast<std::size_t>(idx[static_cast<std::size_t>(c)])];
    Rational det{1}; int sign = 1;
    for (int col = 0; col < k; ++col) {
      int pivot = -1;
      for (int r = col; r < k; ++r) if (!a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)].is_zero()) { pivot = r; break; }
      if (pivot < 0) return Rational{0};
      if (pivot != col) { std::swap(a[static_cast<std::size_t>(col)], a[static_cast<std::size_t>(pivot)]); sign = -sign; }
      const Rational piv = a[static_cast<std::size_t>(col)][static_cast<std::size_t>(col)];
      det = canon_rat_mul(det, piv);
      for (int r = col + 1; r < k; ++r) {
        if (a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)].is_zero()) continue;
        const auto factor = canon_rat_div(a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)], piv);
        if (!factor) return Rational{0};
        for (int c = col; c < k; ++c) {
          const Rational sub = canon_rat_mul(*factor, a[static_cast<std::size_t>(col)][static_cast<std::size_t>(c)]);
          a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = canon_rat_sub(a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)], sub);
        }
      }
    }
    return sign < 0 ? canon_rat_neg(det) : det;
  };
  // Kernel test for the strict (Property::Positive) variant: exact
  // Gauss-Jordan RREF of Q; every nullspace basis vector must have first
  // component 0. Sound and complete for a PSD Q on the hyperplane v_0 = 1
  // (see the header comment). Returns false on a non-pivotable column,
  // which cannot happen for a pivot chosen from a nonzero entry.
  const auto kernel_first_component_zero = [&](const std::vector<std::vector<Rational>>& mat) -> bool {
    std::vector<std::vector<Rational>> a = mat;
    std::vector<int> pivot_col_for_row;
    std::vector<bool> is_pivot(static_cast<std::size_t>(n), false);
    int row = 0;
    for (int col = 0; col < n && row < n; ++col) {
      int pivot = -1;
      for (int r = row; r < n; ++r)
        if (!a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)].is_zero()) { pivot = r; break; }
      if (pivot < 0) continue;
      std::swap(a[static_cast<std::size_t>(row)], a[static_cast<std::size_t>(pivot)]);
      const Rational piv = a[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
      for (int c = col; c < n; ++c) {
        const auto scaled = canon_rat_div(a[static_cast<std::size_t>(row)][static_cast<std::size_t>(c)], piv);
        if (!scaled) return false;
        a[static_cast<std::size_t>(row)][static_cast<std::size_t>(c)] = *scaled;
      }
      for (int r = 0; r < n; ++r) {
        if (r == row || a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)].is_zero()) continue;
        const Rational factor = a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)];
        for (int c = col; c < n; ++c) {
          const Rational sub = canon_rat_mul(factor, a[static_cast<std::size_t>(row)][static_cast<std::size_t>(c)]);
          a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] =
              canon_rat_sub(a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)], sub);
        }
      }
      pivot_col_for_row.push_back(col);
      is_pivot[static_cast<std::size_t>(col)] = true;
      ++row;
    }
    for (int free_col = 0; free_col < n; ++free_col) {
      if (is_pivot[static_cast<std::size_t>(free_col)]) continue;
      // Nullspace basis vector for this free variable: 1 at free_col,
      // -RREF[row][free_col] at each pivot column, 0 elsewhere. Only its
      // first component matters here.
      Rational first_component = free_col == 0 ? Rational{1} : Rational{0};
      for (std::size_t r = 0; r < pivot_col_for_row.size(); ++r)
        if (pivot_col_for_row[r] == 0)
          first_component = canon_rat_neg(a[r][static_cast<std::size_t>(free_col)]);
      if (!first_component.is_zero()) return false;
    }
    return true;
  };
  const auto build_matrix = [&](const std::vector<Rational>& vars) {
    std::vector<std::vector<Rational>> mat(static_cast<std::size_t>(n), std::vector<Rational>(static_cast<std::size_t>(n), Rational{0}));
    for (const auto& [i, j] : var_pairs) {
      mat[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = vars[static_cast<std::size_t>(var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)])];
      mat[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] = mat[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
    }
    return mat;
  };
  // Exact PSD test by symmetric elimination in pivot order (see the
  // header comment): a positive pivot is eliminated, a zero pivot forces
  // a zero row/column, a negative diagonal or a zero pivot with a nonzero
  // row refutes PSD. Equivalent to all principal minors >= 0, in O(k^3)
  // instead of 2^k determinants -- essential at n=15.
  const auto is_psd_elim = [](const std::vector<std::vector<Rational>>& mat_in) -> bool {
    std::vector<std::vector<Rational>> a = mat_in;
    const int k = static_cast<int>(a.size());
    std::vector<char> alive(static_cast<std::size_t>(k), 1);
    for (int p = 0; p < k; ++p) {
      if (!alive[static_cast<std::size_t>(p)]) continue;
      const Rational pivot = a[static_cast<std::size_t>(p)][static_cast<std::size_t>(p)];
      if (pivot.sign() < 0) return false;
      if (pivot.is_zero()) {
        for (int q = 0; q < k; ++q)
          if (alive[static_cast<std::size_t>(q)] && q != p &&
              !a[static_cast<std::size_t>(p)][static_cast<std::size_t>(q)].is_zero())
            return false;
        alive[static_cast<std::size_t>(p)] = 0;
        continue;
      }
      // Scaled pivot row once per pivot: a[q][p] * a[p][r] / pivot becomes
      // a[q][p] * (a[p][r] / pivot) -- one division per row entry instead
      // of a multiply+divide per matrix entry.
      std::vector<Rational> prow(static_cast<std::size_t>(k), Rational{0});
      for (int r = 0; r < k; ++r) {
        if (!alive[static_cast<std::size_t>(r)] || r == p) continue;
        const auto scaled = canon_rat_div(a[static_cast<std::size_t>(p)][static_cast<std::size_t>(r)], pivot);
        if (!scaled) return false;
        prow[static_cast<std::size_t>(r)] = *scaled;
      }
      for (int q = 0; q < k; ++q) {
        if (!alive[static_cast<std::size_t>(q)] || q == p) continue;
        for (int r = 0; r < k; ++r) {
          if (!alive[static_cast<std::size_t>(r)] || r == p) continue;
          a[static_cast<std::size_t>(q)][static_cast<std::size_t>(r)] =
              canon_rat_sub(a[static_cast<std::size_t>(q)][static_cast<std::size_t>(r)],
                            canon_rat_mul(a[static_cast<std::size_t>(q)][static_cast<std::size_t>(p)],
                                          prow[static_cast<std::size_t>(r)]));
        }
      }
      alive[static_cast<std::size_t>(p)] = 0;
    }
    return true;
  };
  // Violation score for the large-n descent (n > 10): same elimination,
  // counting negative pivots / zero pivots with nonzero rows and their
  // magnitude. Score 0 iff PSD (same argument as is_psd_elim), so
  // descent acceptance on score 0 stays exact; only the gradient is a
  // heuristic. Eliminating through a negative pivot keeps the score
  // informative instead of stopping at the first violation.
  const auto psd_score_elim = [&](const std::vector<std::vector<Rational>>& mat_in,
                                  long long count_limit) -> std::pair<long long, Rational> {
    std::vector<std::vector<Rational>> a = mat_in;
    const int k = static_cast<int>(a.size());
    std::vector<char> alive(static_cast<std::size_t>(k), 1);
    long long count = 0;
    Rational magnitude{0};
    for (int p = 0; p < k; ++p) {
      if (!alive[static_cast<std::size_t>(p)]) continue;
      const Rational pivot = a[static_cast<std::size_t>(p)][static_cast<std::size_t>(p)];
      if (pivot.sign() < 0) {
        ++count;
        magnitude = canon_rat_add(magnitude, canon_rat_neg(pivot));
        if (count > count_limit) return {count, magnitude};
      } else if (pivot.is_zero()) {
        bool bad = false;
        for (int q = 0; q < k; ++q) {
          if (!alive[static_cast<std::size_t>(q)] || q == p) continue;
          const Rational v = a[static_cast<std::size_t>(p)][static_cast<std::size_t>(q)];
          if (!v.is_zero()) {
            bad = true;
            magnitude = canon_rat_add(magnitude, v.sign() < 0 ? canon_rat_neg(v) : v);
          }
        }
        if (bad) {
          ++count;
          if (count > count_limit) return {count, magnitude};
        }
        alive[static_cast<std::size_t>(p)] = 0;
        continue;
      }
      std::vector<Rational> prow(static_cast<std::size_t>(k), Rational{0});
      for (int r = 0; r < k; ++r) {
        if (!alive[static_cast<std::size_t>(r)] || r == p) continue;
        const auto scaled = canon_rat_div(a[static_cast<std::size_t>(p)][static_cast<std::size_t>(r)], pivot);
        if (!scaled) return {count + 1, magnitude};
        prow[static_cast<std::size_t>(r)] = *scaled;
      }
      for (int q = 0; q < k; ++q) {
        if (!alive[static_cast<std::size_t>(q)] || q == p) continue;
        for (int r = 0; r < k; ++r) {
          if (!alive[static_cast<std::size_t>(r)] || r == p) continue;
          a[static_cast<std::size_t>(q)][static_cast<std::size_t>(r)] =
              canon_rat_sub(a[static_cast<std::size_t>(q)][static_cast<std::size_t>(r)],
                            canon_rat_mul(a[static_cast<std::size_t>(q)][static_cast<std::size_t>(p)],
                                          prow[static_cast<std::size_t>(r)]));
        }
      }
      alive[static_cast<std::size_t>(p)] = 0;
    }
    return {count, magnitude};
  };
  // PSD on the given index list; entries outside `allowed` (partial
  // search) are not checked. PSD only (>= 0): strictness for
  // Property::Positive is layered on top by the kernel test in
  // `acceptable`, not by requiring every minor > 0.
  const auto psd_on_allowed = [&](const std::vector<std::vector<Rational>>& mat,
                                  const std::vector<int>& allowed) -> bool {
    // Identity subset: no submatrix copy -- is_psd_elim copies once internally.
    if (allowed.size() == mat.size()) {
      bool identity = true;
      for (std::size_t i = 0; i < allowed.size(); ++i)
        if (allowed[i] != static_cast<int>(i)) { identity = false; break; }
      if (identity) return is_psd_elim(mat);
    }
    std::vector<std::vector<Rational>> sub(allowed.size());
    for (std::size_t r = 0; r < allowed.size(); ++r) {
      sub[r].resize(allowed.size());
      for (std::size_t c = 0; c < allowed.size(); ++c)
        sub[r][c] = mat[static_cast<std::size_t>(allowed[r])][static_cast<std::size_t>(allowed[c])];
    }
    return is_psd_elim(sub);
  };
  const auto all_indices = [&] {
    std::vector<int> idx;
    for (int i = 0; i < n; ++i) idx.push_back(i);
    return idx;
  };
  // Apply the first `count` free-variable assignments onto `vars`
  // (starting from a `particular` copy): free vars take the assignment,
  // pivot vars take -sum_t assignment[t] * RREF[pivot][t].
  auto apply_assignment = [&](std::vector<Rational>& vars,
                              const std::vector<Rational>& assignment, std::size_t count) {
    const std::size_t fc = free_cols.size();
    for (std::size_t t = 0; t < count; ++t)
      vars[static_cast<std::size_t>(free_cols[t])] = canon_rat_add(vars[static_cast<std::size_t>(free_cols[t])], assignment[t]);
    for (std::size_t p = 0; p < pivot_cols.size(); ++p) {
      Rational acc = vars[static_cast<std::size_t>(pivot_cols[p])];
      for (std::size_t t = 0; t < count; ++t) {
        const Rational& entry = rref_free[p * fc + t];
        if (!assignment[t].is_zero() && !entry.is_zero())
          acc = canon_rat_sub(acc, canon_rat_mul(assignment[t], entry));
      }
      vars[static_cast<std::size_t>(pivot_cols[p])] = acc;
    }
  };
  auto vars_for = [&](const std::vector<Rational>& assignment) {
    std::vector<Rational> vars = particular;
    apply_assignment(vars, assignment, assignment.size());
    return vars;
  };  // Full-matrix acceptance: PSD, and for the strict variant the kernel
  // test. Partial (allowed-subset) checks use psd_on_allowed alone,
  // which is a necessary condition for PSD and therefore a safe prune.
  const auto acceptable = [&](const std::vector<std::vector<Rational>>& mat) -> bool {
    if (!psd_on_allowed(mat, all_indices())) return false;
    return !require_positive_definite || kernel_first_component_zero(mat);
  };
  if (free_cols.empty()) return acceptable(build_matrix(vars_for({})));
  if (acceptable(build_matrix(vars_for(std::vector<Rational>(free_cols.size(), Rational{0}))))) return true;
  // Bounded rational grid, simplest values first, bounded by coefficient
  // size (capped at 8). Missing the grid is a refusal, not a disproof.
  long long bound = 2;
  for (const auto& [exps, c] : coeffs) {
    (void)exps;
    const Rational mag = c.sign() < 0 ? canon_rat_neg(c) : c;
    while (bound < 8 && mag > Rational{bound}) ++bound;
  }
  // last_affecting[v]: last free-variable position influencing Q entry v.
  std::vector<int> last_affecting(static_cast<std::size_t>(nvars), -1);
  for (std::size_t t = 0; t < free_cols.size(); ++t)
    last_affecting[static_cast<std::size_t>(free_cols[t])] = static_cast<int>(t);
  for (std::size_t p = 0; p < pivot_cols.size(); ++p)
    for (std::size_t t = 0; t < free_cols.size(); ++t)
      if (!rref_free[p * free_cols.size() + t].is_zero())
        last_affecting[static_cast<std::size_t>(pivot_cols[p])] = static_cast<int>(t);
  // Fixed-diagonal impossibility: a diagonal Q entry untouched by every free
  // variable must already be >= 0 (PSD). For the strict variant only the
  // first entry is additionally required > 0: Q00 = p(0), so Q00 fixed at
  // 0 rejects e.g. (x^2+y^2)^2 in O(1). A fixed 0 on a later diagonal
  // (e.g. the xy entry of x^4+y^4+z^4+1) is not an impossibility under
  // the kernel criterion, so it is left to the search.
  for (int i = 0; i < n; ++i) {
    const int v = var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)];
    if (v >= 0 && last_affecting[static_cast<std::size_t>(v)] < 0) {
      const int s = particular[static_cast<std::size_t>(v)].sign();
      if (s < 0 || (require_positive_definite && i == 0 && s == 0)) return false;
    }
  }
  // Fixed-submatrix impossibility: every entry with last_affecting < 0 is
  // the same in every candidate, so a principal submatrix built only from
  // fixed entries must be PSD in every candidate. A negative minor here
  // rejects in O(2^n) instead of exhausting the descent budget (e.g. a
  // degree-4 trivariate form whose degree-2 block is fixed and indefinite).
  // Skipped for n > 10 (quadrivariate n=15, quinary n=21): the 2^n enumeration is the
  // cost being avoided there; the fixed-diagonal check above still runs.
  if (n <= 10) {
    const std::vector<std::vector<Rational>> fixed_mat = build_matrix(particular);
    for (int mask = 1; mask < (1 << n); ++mask) {
      std::vector<int> idx;
      bool all_fixed = true;
      for (int t = 0; t < n && all_fixed; ++t) {
        if ((mask & (1 << t)) == 0) continue;
        idx.push_back(t);
        for (int u : idx) {
          const int vi = var_index[static_cast<std::size_t>(t)][static_cast<std::size_t>(u)];
          const int v = vi >= 0 ? vi : var_index[static_cast<std::size_t>(u)][static_cast<std::size_t>(t)];
          if (v >= 0 && last_affecting[static_cast<std::size_t>(v)] >= 0) { all_fixed = false; break; }
        }
      }
      if (all_fixed && !idx.empty() && principal_det(fixed_mat, idx).sign() < 0) return false;
    }
  }
  const auto make_candidates = [&](std::vector<long long> dens) {
    std::vector<Rational> cands;
    for (long long den : dens)
      for (long long num = -bound * den; num <= bound * den; ++num) {
        const Rational cand(num, den);
        if (std::find(cands.begin(), cands.end(), cand) == cands.end()) cands.push_back(cand);
      }
    std::sort(cands.begin(), cands.end(), [](const Rational& a, const Rational& b) {
      const Rational aa = a.sign() < 0 ? canon_rat_neg(a) : a;
      const Rational bb = b.sign() < 0 ? canon_rat_neg(b) : b;
      if (aa != bb) return aa < bb;
      return a.denominator() < b.denominator();
    });
    return cands;
  };
  if (free_cols.size() <= 3u) {
    // Exact (within the bounded grid) depth-first search for low free
    // dimension; partial minors prune subtrees as soon as they fail.
    const std::vector<Rational> candidates = make_candidates({1LL, 2LL, 3LL, 4LL, 6LL, 8LL});
    std::vector<Rational> assignment(free_cols.size(), Rational{0});
    std::function<bool(std::size_t)> search = [&](std::size_t pos) -> bool {
      {
        std::vector<Rational> prefix_vars = particular;
        apply_assignment(prefix_vars, assignment, pos);        std::vector<int> allowed;
        for (int i = 0; i < n; ++i) {
          bool determined = true;
          for (int j = 0; j < n; ++j) {
            const int vi = var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
            const int vj = var_index[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)];
            const int v = vi >= 0 ? vi : vj;
            if (v >= 0 && last_affecting[static_cast<std::size_t>(v)] >= static_cast<int>(pos)) { determined = false; break; }
          }
          if (determined) allowed.push_back(i);
        }
        if (!allowed.empty() && !psd_on_allowed(build_matrix(prefix_vars), allowed)) return false;
      }
      if (pos == free_cols.size()) return acceptable(build_matrix(vars_for(assignment)));
      for (const Rational& cand : candidates) {
        assignment[pos] = cand;
        if (search(pos + 1)) return true;
      }
      return false;
    };
    return search(0);
  }
  // Free dimension >= 4 (degree-12 univariate, degree-4 bivariate,
  // trivariate and quadrivariate): an exhaustive grid is exponential
  // (~200^6) and must NOT be attempted. Use a hard-budgeted coordinate
  // descent over the bounded grid instead: only a fully PSD/PD candidate
  // (elimination PSD check + kernel test) is accepted, so the heuristic
  // affects speed only, never soundness. Evaluation budget caps the
  // worst case regardless of the input. The trivariate degree-4 Gram has
  // n=10 (1023 principal minors per evaluation vs 63 for n<=6), so its
  // budget is reduced to keep the wall-time cap comparable; the
  // quadrivariate Gram (n=15, ~50 free variables) scores with the O(n^3)
  // elimination score instead of enumerating minors. Missing the budget
  // is a refusal, not a disproof, exactly as with the grid bound.
  long long eval_budget = n > 6 ? 1500 : 12000;
  bool budget_exhausted = false;
  // Score: (number of violations, total violation magnitude), always
  // from the O(n^3) symmetric-elimination score (psd_score_elim):
  // score 0 iff PSD, same argument as is_psd_elim. The previous
  // principal-minor enumeration (2^n determinants per evaluation) for
  // n <= 10 was only a heuristic gradient and cost orders of magnitude
  // more; acceptance still requires score 0 plus the kernel test.
  // count_limit: stop as soon as the count exceeds it (candidate worse
  // than the incumbent by count alone).
  const auto evaluate = [&](const std::vector<Rational>& assignment, long long count_limit) {
    if (budget_exhausted) return std::pair<long long, Rational>{-1, Rational{0}};
    if (--eval_budget < 0) { budget_exhausted = true; return std::pair<long long, Rational>{-1, Rational{0}}; }
    return psd_score_elim(build_matrix(vars_for(assignment)), count_limit);
  };
  const auto is_accepted = [&](const std::vector<Rational>& assignment) -> bool {
    return !require_positive_definite || kernel_first_component_zero(build_matrix(vars_for(assignment)));
  };
  const auto descent = [&](std::vector<Rational> assignment,
                           const std::vector<Rational>& candidates) -> bool {
    auto current = evaluate(assignment, (1LL << 60));
    if (current.first == 0) return is_accepted(assignment);
    for (int step = 0; step < 60 && !budget_exhausted; ++step) {
      auto best = current;
      std::size_t best_pos = free_cols.size();
      Rational best_cand;
      for (std::size_t t = 0; t < assignment.size(); ++t) {
        for (const Rational& cand : candidates) {
          if (cand == assignment[t]) continue;
          std::vector<Rational> trial = assignment;
          trial[t] = cand;
          const auto score = evaluate(trial, best.first);
          if (score.first >= 0 && score < best) { best = score; best_pos = t; best_cand = cand; }
          if (budget_exhausted) break;
        }
        if (budget_exhausted) break;
      }
      if (best_pos == assignment.size() || budget_exhausted) return false;
      assignment[best_pos] = best_cand;
      current = best;
      if (current.first == 0) return is_accepted(assignment);
    }
    return current.first == 0 && is_accepted(assignment);
  };
  std::vector<Rational> zero_assignment(free_cols.size(), Rational{0});
  if (descent(zero_assignment, make_candidates({1LL, 2LL}))) return true;
  if (budget_exhausted) return false;
  if (descent(zero_assignment, make_candidates({1LL, 2LL, 3LL, 4LL, 6LL, 8LL}))) return true;
  return false;
}

// NonPositive via declared predicates: negative(x) (kind or less(x,0)) implies
// Memoized wrapper: gram_sos is a pure function of (expr, flag) -- no
// Assumptions input -- and prove()/decide()/sign_of() re-ask it on the
// same expression dozens of times per test. Thread-local, small, and
// checked before any work; expr_equal is structural, so distinct but
// equal expressions share entries and no verdict is ever shared across
// different inputs.
bool gram_sos_nonnegative(const Expression& expr, bool require_positive_definite) {
  struct Entry { Expression key; bool flag; bool result; };
  static thread_local std::vector<Entry> cache;
  for (auto it = cache.rbegin(); it != cache.rend(); ++it)
    if (it->flag == require_positive_definite && expr_equal(it->key, expr))
      return it->result;
  const bool result = gram_sos_nonnegative_impl(expr, require_positive_definite);
  if (cache.size() >= 16u) cache.erase(cache.begin());
  cache.push_back(Entry{expr, require_positive_definite, result});
  return result;
}

}  // namespace symmath
