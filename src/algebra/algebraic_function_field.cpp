// Priority 5 (first increment): quadratic function fields y^2 = f(x)
// over Q(x).
//
// Scope, stated honestly: ONLY degree 2 in y. Elements are
// a(x) + b(x)*y with a, b in Q(x); y^2 is reduced to f(x). No
// y^n = f(x) for n >= 3 and no general monic quadratic
// y^2 + A(x)*y + B(x) are implemented (future work) -- nothing here
// pretends otherwise.
//
// Q(x) reuses the existing rational-polynomial kernel in
// algebraic_internal.hpp (detail::p_gcd_monic, p_exact_quotient,
// p_divrem, p_mul, p_deriv, squarefree_decomp, ...); no second
// polynomial/gcd implementation is introduced. A RationalFunction is
// stored reduced (num, den with gcd 1, den monic).
//
// Irreducibility: y^2 - f is irreducible over Q(x) iff f is not a
// square in Q(x). That is decided from the squarefree decomposition
// of f over Q[x] (detail::squarefree_decomp): f is a square iff every
// squarefree component occurs with even multiplicity and the leading
// coefficient of f is a rational square. In the positive case the
// candidate root (product of the squarefree components raised to
// half their multiplicity, times a rational square root of the
// leading coefficient) is verified by exact reconstruction, so a
// "square" verdict is certified; an odd multiplicity is a proof of
// non-squareness by the uniqueness of the squarefree decomposition
// in characteristic 0.
//
// Arithmetic: products use y^2 -> f; inverses use the norm
// N(a + b y) = (a + b y)(a - b y) = a^2 - b^2 f, so
// (a + b y)^{-1} = (a - b y) / N(a + b y). For a valid field the norm
// of a non-zero element is never zero (norm zero would give
// (a/b)^2 = f in Q(x), contradicting non-squareness); the
// NonInvertible branch is defensive only.
//
// Differentiation is implicit: differentiating y^2 = f(x) gives
// 2*y*(dy/dx) = f'(x), hence dy/dx = f'(x)/(2y). Represented exactly
// as (f'(x)/(2 f(x))) * y, using 1/y = y/f.
#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace symmath::algebraic {
namespace {

RationalFunction rf_zero_value() {
  RationalFunction r;
  r.num = {};
  r.den = {Rational{1}};
  return r;
}
RationalFunction rf_one_value() {
  RationalFunction r;
  r.num = {Rational{1}};
  r.den = {Rational{1}};
  return r;
}
bool rf_equal(const RationalFunction& a, const RationalFunction& b) {
  return a.num == b.num && a.den == b.den;
}
bool same_f(const FunctionField& a, const FunctionField& b) { return a.f() == b.f(); }

template <typename T>
Result<T> invalid_field_result() {
  return Result<T>::make_err(ErrorCode::InvalidPolynomial, "invalid function field");
}
template <typename T>
Result<T> domain_mismatch_result() {
  return Result<T>::make_err(ErrorCode::DomainMismatch, "different f(x) (different function fields)");
}

// Normalize a (possibly manually built) RationalFunction through the
// public factory, so every FFElement part satisfies the invariants.
Result<RationalFunction> normalize_rf(const RationalFunction& r, const Limits& limits) {
  return make_rational_function(r.num, r.den, limits);
}

Result<FFElement> make_ff_element(const FunctionField& field, const RationalFunction& a_in,
                                  const RationalFunction& b_in) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  auto a = normalize_rf(a_in, field.limits());
  if (!a.ok) return Result<FFElement>::make_err(a.error.code, a.error.message);
  auto b = normalize_rf(b_in, field.limits());
  if (!b.ok) return Result<FFElement>::make_err(b.error.code, b.error.message);
  FFElement e;
  e.field_ = field;
  e.a_ = std::move(a.value);
  e.b_ = std::move(b.value);
  return Result<FFElement>::make_ok(std::move(e));
}

Result<RationalFunction> field_f_rf(const FunctionField& field) {
  return rational_function_from_poly(field.f(), field.limits());
}

// -------------------------------------------------------- square in Q(x) --
// Squarefree-decomposition test, with exact reconstruction in the
// positive case (see file header).
Result<bool> is_square_in_qx_impl(const QPoly& f_in, const Limits& limits) {
  QPoly f = f_in;
  detail::trim(f);
  if (f.empty()) return Result<bool>::make_ok(true);  // 0 = 0^2
  if (static_cast<std::uint32_t>(detail::degree_of_poly(f)) > limits.max_degree)
    return Result<bool>::make_err(ErrorCode::BudgetExceeded, "degree over limit");
  if (detail::max_coeff_bits(f) > limits.max_coeff_bits)
    return Result<bool>::make_err(ErrorCode::BudgetExceeded, "coefficient bits over limit");

  const auto decomp = detail::squarefree_decomp(f);
  for (const auto& [sf, mult] : decomp)
    if (mult % 2 != 0) return Result<bool>::make_ok(false);

  // All multiplicities even: candidate monic root h.
  QPoly h{Rational{1}};
  for (const auto& [sf, mult] : decomp)
    for (std::uint32_t k = 0; k < mult / 2; ++k) h = detail::p_mul(h, sf);
  const auto lc_sqrt = exact_sqrt(f.back());
  if (!lc_sqrt) return Result<bool>::make_ok(false);  // leading coefficient not a rational square
  const QPoly check =
      detail::p_scale(detail::p_mul(h, h), detail::r_mul(*lc_sqrt, *lc_sqrt));
  if (check != f)
    return Result<bool>::make_err(ErrorCode::InternalInvariant,
                                  "squarefree decomposition did not reconstruct f");
  return Result<bool>::make_ok(true);
}

}  // namespace

// ------------------------------------------------------- RationalFunction --

Result<RationalFunction> make_rational_function(const QPoly& num_in, const QPoly& den_in,
                                                const Limits& limits) {
  QPoly num = num_in;
  QPoly den = den_in;
  detail::trim(num);
  detail::trim(den);
  if (den.empty())
    return Result<RationalFunction>::make_err(ErrorCode::DivisionByZero,
                                              "rational function with zero denominator");
  if (num.empty()) return Result<RationalFunction>::make_ok(rf_zero_value());
  const QPoly g = detail::p_gcd_monic(num, den);
  const auto qn_opt = detail::p_exact_quotient(num, g);
  const auto qd_opt = detail::p_exact_quotient(den, g);
  if (!qn_opt || !qd_opt)
    return Result<RationalFunction>::make_err(ErrorCode::InternalInvariant,
                                              "gcd did not divide numerator/denominator");
  QPoly qn = *qn_opt;
  QPoly qd = *qd_opt;
  detail::trim(qn);
  detail::trim(qd);
  if (qn.empty()) return Result<RationalFunction>::make_ok(rf_zero_value());
  if (qd.empty())
    return Result<RationalFunction>::make_err(ErrorCode::InternalInvariant,
                                              "reduced denominator is zero");
  const auto inv_lc = detail::r_div(Rational{1}, qd.back());
  if (!inv_lc)
    return Result<RationalFunction>::make_err(ErrorCode::InternalInvariant,
                                              "denominator leading coefficient is zero");
  qn = detail::p_scale(qn, *inv_lc);  // make den monic, scaling both parts
  qd = detail::p_scale(qd, *inv_lc);
  detail::trim(qn);
  detail::trim(qd);
  if (static_cast<std::uint32_t>(detail::degree_of_poly(qn)) > limits.max_degree ||
      static_cast<std::uint32_t>(detail::degree_of_poly(qd)) > limits.max_degree)
    return Result<RationalFunction>::make_err(ErrorCode::BudgetExceeded,
                                              "reduced degree over limit");
  if (detail::max_coeff_bits(qn) > limits.max_coeff_bits ||
      detail::max_coeff_bits(qd) > limits.max_coeff_bits)
    return Result<RationalFunction>::make_err(ErrorCode::BudgetExceeded,
                                              "reduced coefficient bits over limit");
  RationalFunction rf;
  rf.num = std::move(qn);
  rf.den = std::move(qd);
  return Result<RationalFunction>::make_ok(std::move(rf));
}

Result<RationalFunction> rational_function_from_poly(const QPoly& p, const Limits& limits) {
  return make_rational_function(p, QPoly{Rational{1}}, limits);
}

Result<RationalFunction> rational_function_from_rational(const Rational& r,
                                                         const Limits& limits) {
  QPoly num;
  if (!r.is_zero()) num = {r};
  return make_rational_function(std::move(num), QPoly{Rational{1}}, limits);
}

Result<RationalFunction> add(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits) {
  return make_rational_function(
      detail::p_add(detail::p_mul(a.num, b.den), detail::p_mul(b.num, a.den)),
      detail::p_mul(a.den, b.den), limits);
}
Result<RationalFunction> sub(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits) {
  return make_rational_function(
      detail::p_sub(detail::p_mul(a.num, b.den), detail::p_mul(b.num, a.den)),
      detail::p_mul(a.den, b.den), limits);
}
Result<RationalFunction> neg(const RationalFunction& a, const Limits& limits) {
  return make_rational_function(detail::p_neg(a.num), a.den, limits);
}
Result<RationalFunction> mul(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits) {
  return make_rational_function(detail::p_mul(a.num, b.num), detail::p_mul(a.den, b.den),
                                limits);
}
Result<RationalFunction> inv(const RationalFunction& a, const Limits& limits) {
  if (a.is_zero())
    return Result<RationalFunction>::make_err(ErrorCode::DivisionByZero,
                                              "inverse of the zero rational function");
  return make_rational_function(a.den, a.num, limits);
}
Result<RationalFunction> div(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits) {
  if (b.is_zero())
    return Result<RationalFunction>::make_err(ErrorCode::DivisionByZero,
                                              "division by the zero rational function");
  auto inv_b = inv(b, limits);
  if (!inv_b.ok) return inv_b;
  return mul(a, inv_b.value, limits);
}
Result<RationalFunction> pow(const RationalFunction& a, std::int64_t exponent,
                             const Limits& limits) {
  if (exponent < 0 && a.is_zero())
    return Result<RationalFunction>::make_err(ErrorCode::DivisionByZero,
                                              "zero to a negative power");
  RationalFunction base = a;
  if (exponent < 0) {
    auto inv_a = inv(a, limits);
    if (!inv_a.ok) return inv_a;
    base = inv_a.value;
  }
  RationalFunction result = rf_one_value();
  std::uint64_t e = detail::exponent_magnitude(exponent);
  while (e > 0) {
    if (e & 1ull) {
      auto m = mul(result, base, limits);
      if (!m.ok) return m;
      result = m.value;
    }
    e >>= 1;
    if (e > 0) {
      auto sq = mul(base, base, limits);
      if (!sq.ok) return sq;
      base = sq.value;
    }
  }
  return Result<RationalFunction>::make_ok(std::move(result));
}
Result<bool> is_zero(const RationalFunction& a) { return Result<bool>::make_ok(a.is_zero()); }

Result<RationalFunction> derivative(const RationalFunction& a, const Limits& limits) {
  const QPoly num_d = detail::p_deriv(a.num);
  const QPoly den_d = detail::p_deriv(a.den);
  return make_rational_function(
      detail::p_sub(detail::p_mul(num_d, a.den), detail::p_mul(a.num, den_d)),
      detail::p_mul(a.den, a.den), limits);
}

Result<bool> is_square_in_qx(const QPoly& f, const Limits& limits) {
  return is_square_in_qx_impl(f, limits);
}

// --------------------------------------------------------- FunctionField --

Result<FunctionField> make_function_field(const QPoly& f_in, const Limits& limits) {
  QPoly f = f_in;
  detail::trim(f);
  if (f.empty())
    return Result<FunctionField>::make_err(ErrorCode::InvalidPolynomial,
                                           "defining polynomial f(x) must be non-zero");
  if (static_cast<std::uint32_t>(detail::degree_of_poly(f)) > limits.max_degree)
    return Result<FunctionField>::make_err(ErrorCode::BudgetExceeded, "degree of f over limit");
  if (detail::max_coeff_bits(f) > limits.max_coeff_bits)
    return Result<FunctionField>::make_err(ErrorCode::BudgetExceeded,
                                           "coefficient bits of f over limit");
  const auto square = is_square_in_qx_impl(f, limits);
  if (!square.ok) return Result<FunctionField>::make_err(square.error.code, square.error.message);
  if (square.value)
    return Result<FunctionField>::make_err(
        ErrorCode::ReducibleModulus,
        "y^2 - f(x) is reducible over Q(x): f is a square in Q(x)");
  FunctionField field;
  field.f_ = std::move(f);
  field.limits_ = limits;
  return Result<FunctionField>::make_ok(std::move(field));
}

// ------------------------------------------------------------ FFElement --

Result<FFElement> zero(const FunctionField& field) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_ff_element(field, rf_zero_value(), rf_zero_value());
}
Result<FFElement> one(const FunctionField& field) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_ff_element(field, rf_one_value(), rf_zero_value());
}
Result<FFElement> generator(const FunctionField& field) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_ff_element(field, rf_zero_value(), rf_one_value());
}
Result<FFElement> from_rational(const FunctionField& field, const Rational& r) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  auto a = rational_function_from_rational(r, field.limits());
  if (!a.ok) return Result<FFElement>::make_err(a.error.code, a.error.message);
  return make_ff_element(field, a.value, rf_zero_value());
}
Result<FFElement> from_polynomial(const FunctionField& field, const QPoly& p) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  auto a = rational_function_from_poly(p, field.limits());
  if (!a.ok) return Result<FFElement>::make_err(a.error.code, a.error.message);
  return make_ff_element(field, a.value, rf_zero_value());
}
Result<FFElement> from_rational_function(const FunctionField& field,
                                         const RationalFunction& r) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_ff_element(field, r, rf_zero_value());
}
Result<FFElement> from_ab(const FunctionField& field, const RationalFunction& a,
                          const RationalFunction& b) {
  return make_ff_element(field, a, b);
}

Result<FFElement> add(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid()) return invalid_field_result<FFElement>();
  if (!same_f(a.field(), b.field())) return domain_mismatch_result<FFElement>();
  auto ar = add(a.a(), b.a(), a.field().limits());
  if (!ar.ok) return Result<FFElement>::make_err(ar.error.code, ar.error.message);
  auto br = add(a.b(), b.b(), a.field().limits());
  if (!br.ok) return Result<FFElement>::make_err(br.error.code, br.error.message);
  return make_ff_element(a.field(), ar.value, br.value);
}
Result<FFElement> sub(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid()) return invalid_field_result<FFElement>();
  if (!same_f(a.field(), b.field())) return domain_mismatch_result<FFElement>();
  auto ar = sub(a.a(), b.a(), a.field().limits());
  if (!ar.ok) return Result<FFElement>::make_err(ar.error.code, ar.error.message);
  auto br = sub(a.b(), b.b(), a.field().limits());
  if (!br.ok) return Result<FFElement>::make_err(br.error.code, br.error.message);
  return make_ff_element(a.field(), ar.value, br.value);
}
Result<FFElement> neg(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<FFElement>();
  auto ar = neg(a.a(), a.field().limits());
  if (!ar.ok) return Result<FFElement>::make_err(ar.error.code, ar.error.message);
  auto br = neg(a.b(), a.field().limits());
  if (!br.ok) return Result<FFElement>::make_err(br.error.code, br.error.message);
  return make_ff_element(a.field(), ar.value, br.value);
}
Result<FFElement> mul(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid()) return invalid_field_result<FFElement>();
  if (!same_f(a.field(), b.field())) return domain_mismatch_result<FFElement>();
  const Limits& limits = a.field().limits();
  auto frf = field_f_rf(a.field());
  if (!frf.ok) return Result<FFElement>::make_err(frf.error.code, frf.error.message);
  auto a1a2 = mul(a.a(), b.a(), limits);
  if (!a1a2.ok) return Result<FFElement>::make_err(a1a2.error.code, a1a2.error.message);
  auto b1b2 = mul(a.b(), b.b(), limits);
  if (!b1b2.ok) return Result<FFElement>::make_err(b1b2.error.code, b1b2.error.message);
  auto b1b2f = mul(b1b2.value, frf.value, limits);
  if (!b1b2f.ok) return Result<FFElement>::make_err(b1b2f.error.code, b1b2f.error.message);
  auto part_a = add(a1a2.value, b1b2f.value, limits);
  if (!part_a.ok) return Result<FFElement>::make_err(part_a.error.code, part_a.error.message);
  auto a1b2 = mul(a.a(), b.b(), limits);
  if (!a1b2.ok) return Result<FFElement>::make_err(a1b2.error.code, a1b2.error.message);
  auto a2b1 = mul(b.a(), a.b(), limits);
  if (!a2b1.ok) return Result<FFElement>::make_err(a2b1.error.code, a2b1.error.message);
  auto part_b = add(a1b2.value, a2b1.value, limits);
  if (!part_b.ok) return Result<FFElement>::make_err(part_b.error.code, part_b.error.message);
  return make_ff_element(a.field(), part_a.value, part_b.value);
}
Result<FFElement> conjugate(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<FFElement>();
  auto br = neg(a.b(), a.field().limits());
  if (!br.ok) return Result<FFElement>::make_err(br.error.code, br.error.message);
  return make_ff_element(a.field(), a.a(), br.value);
}
Result<RationalFunction> norm(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<RationalFunction>();
  const Limits& limits = a.field().limits();
  auto frf = field_f_rf(a.field());
  if (!frf.ok) return frf;
  auto a2 = mul(a.a(), a.a(), limits);
  if (!a2.ok) return a2;
  auto b2 = mul(a.b(), a.b(), limits);
  if (!b2.ok) return b2;
  auto b2f = mul(b2.value, frf.value, limits);
  if (!b2f.ok) return b2f;
  return sub(a2.value, b2f.value, limits);
}
Result<FFElement> inv(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<FFElement>();
  if (a.is_zero())
    return Result<FFElement>::make_err(ErrorCode::DivisionByZero,
                                       "inverse of the zero function-field element");
  const Limits& limits = a.field().limits();
  auto n = norm(a);
  if (!n.ok) return Result<FFElement>::make_err(n.error.code, n.error.message);
  if (n.value.is_zero())
    return Result<FFElement>::make_err(ErrorCode::NonInvertible,
                                       "norm is zero for a non-zero element");
  auto neg_b = neg(a.b(), limits);
  if (!neg_b.ok) return Result<FFElement>::make_err(neg_b.error.code, neg_b.error.message);
  auto a_over = div(a.a(), n.value, limits);
  if (!a_over.ok) return Result<FFElement>::make_err(a_over.error.code, a_over.error.message);
  auto b_over = div(neg_b.value, n.value, limits);
  if (!b_over.ok) return Result<FFElement>::make_err(b_over.error.code, b_over.error.message);
  return make_ff_element(a.field(), a_over.value, b_over.value);
}
Result<FFElement> div(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid()) return invalid_field_result<FFElement>();
  if (!same_f(a.field(), b.field())) return domain_mismatch_result<FFElement>();
  if (b.is_zero())
    return Result<FFElement>::make_err(ErrorCode::DivisionByZero,
                                       "division by the zero function-field element");
  auto inv_b = inv(b);
  if (!inv_b.ok) return inv_b;
  return mul(a, inv_b.value);
}
Result<FFElement> pow(const FFElement& a, std::int64_t exponent) {
  if (exponent < 0 && a.is_zero())
    return Result<FFElement>::make_err(ErrorCode::DivisionByZero,
                                       "zero to a negative power");
  FFElement base = a;
  if (exponent < 0) {
    auto inv_a = inv(a);
    if (!inv_a.ok) return inv_a;
    base = inv_a.value;
  }
  auto one_r = one(a.field());
  if (!one_r.ok) return one_r;
  FFElement result = one_r.value;
  std::uint64_t e = detail::exponent_magnitude(exponent);
  while (e > 0) {
    if (e & 1ull) {
      auto m = mul(result, base);
      if (!m.ok) return m;
      result = m.value;
    }
    e >>= 1;
    if (e > 0) {
      auto sq = mul(base, base);
      if (!sq.ok) return sq;
      base = sq.value;
    }
  }
  return Result<FFElement>::make_ok(std::move(result));
}
Result<bool> is_zero(const FFElement& a) { return Result<bool>::make_ok(a.is_zero()); }

Result<bool> equal_same_field(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid())
    return Result<bool>::make_err(ErrorCode::InvalidPolynomial, "invalid function field");
  if (!same_f(a.field(), b.field())) return domain_mismatch_result<bool>();
  return Result<bool>::make_ok(rf_equal(a.a(), b.a()) && rf_equal(a.b(), b.b()));
}

Result<FFElement> dy_dx(const FunctionField& field) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  const QPoly fp = detail::p_deriv(field.f());
  const QPoly two_f = detail::p_scale(field.f(), Rational{2});
  auto b_rf = make_rational_function(fp, two_f, field.limits());
  if (!b_rf.ok) return Result<FFElement>::make_err(b_rf.error.code, b_rf.error.message);
  return make_ff_element(field, rf_zero_value(), b_rf.value);
}

Result<FFElement> derivative(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<FFElement>();
  const Limits& limits = a.field().limits();
  auto da = derivative(a.a(), limits);
  if (!da.ok) return Result<FFElement>::make_err(da.error.code, da.error.message);
  auto db = derivative(a.b(), limits);
  if (!db.ok) return Result<FFElement>::make_err(db.error.code, db.error.message);
  // b-part: b' + b * (f'/(2f)); the second factor is dy_dx's b-part.
  auto dy = dy_dx(a.field());
  if (!dy.ok) return Result<FFElement>::make_err(dy.error.code, dy.error.message);
  auto b_times = mul(a.b(), dy.value.b(), limits);
  if (!b_times.ok) return Result<FFElement>::make_err(b_times.error.code, b_times.error.message);
  auto part_b = add(db.value, b_times.value, limits);
  if (!part_b.ok) return Result<FFElement>::make_err(part_b.error.code, part_b.error.message);
  return make_ff_element(a.field(), da.value, part_b.value);
}

}  // namespace symmath::algebraic
